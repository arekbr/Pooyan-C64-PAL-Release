// Game loop and PAL raster timing.
#include <c64/vic.h>
#include <c64/cia.h>
#include <c64/memmap.h>
#include <string.h>
#include <oscar.h>
#include "petla.h"
#include "wejscie.h"
#include "sprajty_gry.h"
#include "sprzet.h"
#include "dzwiek.h"
// The loop lives in RAM and reaches the cartridge through resident bank wrappers.
#include "../logic/pamiec.h"
#include "../logic/procedury.h"
#include "banki.h"
#define sprajty_init	b_sprajty_init
#define sprajty_klatka	b_sprajty_klatka
#include "ekran.h"
#include "tlo.h"
#define tlo_init	b_tlo_init
#define tlo_klatka	b_tlo_klatka
#define tlo_wszystko	b_tlo_wszystko
#define RAM_AUTOMATU_C64	((char *)(0x8000 + RAM_OFF))	// $0900-$1DFF  Arcade RAM $8000-$94ff mapped with 16-bit wrap.
#define RAM_AUTOMATU_ROZMIAR	0x1500

u8 petla_spoznienia;
u8 petla_takt, petla_linia;		// Frame counter and raster line pair at the start of the step.

__asm nmi_pusty
{
	rti
}

// Cold start values for the queues, switches and score table ($0092-$01d2).
static void automat_start(void)
{
	u8 d, a;

	memset(ZAPIS(0x8800), 0, 0x07FE);	// $010F-$0111  Clear $8800-$8ffd.
	MEM(A_test_rom_wynik) = 0x10;		// The arcade startup expects sixteen good ROM blocks.
	MEM(A_dzwiek_bajt_nieczytany) = 8;	// $0113
	memset(ZAPIS(0x88C0), 0xFF, 0x40);	// Mark every event slot free.
	memset(ZAPIS(A_dzwiek_kolejka), 0xFF, 0x1C);
	MEM(A_dzwiek_kolejka_zapis) = 0x43;
	MEM(A_dzwiek_kolejka_odczyt) = 0x43;
	sprzet_zatrzask(7, 1);			// $0131  Upright display.
	MEM(A_odwroc_ekran_flaga) = 1;
	MEM(A_kolejka_zapis) = 0xC0;
	MEM(A_kolejka_odczyt) = 0xC0;
	memset(ZAPIS(0x8000), 0x10, 0x0401);	// $013D-$0148  Colour RAM and the first video RAM byte.
	MEM(A_wymaz_wskaznik) = 0x00;		// $014A  Begin the wipe at $8400.
	MEM(A_wymaz_wskaznik + 1) = 0x84;
	MEM(A_wymaz_licznik) = 0x20;
	d = (u8)~sprzet_wejscie(4);		// Invert DSW1 so a set bit means on.
	MEM(A_dip_obudowa_pionowa) = (d >> 2) & 1;
	MEM(A_dip_bonus_zycia) = (d >> 3) & 1;
	MEM(A_dip_trudnosc) = (d >> 4) & 7;
	MEM(A_dip_dzwiek_demo) = (d >> 7) & 1;
	a = d & 3;
	MEM(A_liczba_zyc_dip) = a == 3 ? 0xFF : a + 3;
	d = sprzet_wejscie(3);			// Use each nibble of DSW0 to index the coin table at $0053.
	MEM(A_przelicznik_coin2) = TABN(tab_monety_dsw0, d >> 4);
	a = TABN(tab_monety_dsw0, d & 0x0F);
	MEM(A_przelicznik_coin1) = a;
	memset(ZAPIS(0x9410), a, 0x30);		// $01EA  Keep the accumulator value from the first coin lookup.
	memset(ZAPIS(0x9010), a, 0x30);
	memset(ZAPIS(0x8440), 0x1E, 0x03C0);	// Video RAM from $8440 through $87ff.
	dzwiek_wyslij_do_cpu(0);		// $01AB  Reset all sound slots.
	for (u8 i = 0; i < 30; i += 3)		// $01B3  Ten packed decimal scores of 10,000.
	{
		MEM(A_tabela_wynikow + i) = 0;
		MEM(A_tabela_wynikow + 1 + i) = 0;
		MEM(A_tabela_wynikow + 2 + i) = 1;
	}
	MEM(0x88AA) = 1;			// $01C3  Initial high score.
	memset(ZAPIS(A_tabela_czasow_gry), 0, 0x1E);
}

static void kolejka_oproznij(void)
{
	// The final call sees an empty queue and blinks the player label.
	for (u8 n = PETLA_MAX_POLECEN + 1; n; --n)
		if (!petla_glowna())
			break;
}

// Read input, run the arcade tick, then drain the event queue.
static void krok_gry(void)
{
	tlok = spr_gotowy == 0xff;
	wejscie_klatka();
	nmi_obsluga();
	kolejka_oproznij();
}

// Measure elapsed time in pairs of raster lines (126 cycles). Saturate at 255.
u8 petla_czas(void)
{
	u8 k = rirq_count;
	u8 r = vic.raster, w = vic.ctrl1;
	if (k != rirq_count)			// Retry if the frame IRQ interrupted the sample.
	{
		k = rirq_count;
		r = vic.raster;
		w = vic.ctrl1;
	}
	// Count line pairs from raster line 251 and wrap after line 311.
	u8 p;
	if (w & 0x80)
		p = (u8)(r + 5) >> 1;
	else if (r >= 251)
		p = (u8)(r - 251) >> 1;
	else
		p = 30 + (r >> 1);
	k -= petla_takt;
	if (k > 1 || (k && p >= petla_linia))
		return 255;
	if (k)
		return p + 156 - petla_linia;
	return p - petla_linia;
}

static void krok_start(void)
{
	petla_linia = 0;
	petla_takt = rirq_count;
	petla_linia = petla_czas();
	petla_takt = rirq_count;
}

// The arcade redraws the scene one row at a time. Blank the display, run the wipe without waiting
// for individual frames, then reveal the complete playfield.
#define TLO_CZAS_START	133		// Latest safe start time for drawing the background.
#define ZASLONA_START	80		// Cover the initial wipe.
static void czekaj_klatke(void)
{
	u8 c = rirq_count;
	while (c == rirq_count)
		;
}

static void plan_wydaj(void)			// Wait for the IRQ to take the previous plan.
{
	while (spr_gotowy != 0xff)
		;
	sprajty_wydaj();
}

static void zaslona_krok(void)
{
	czekaj_klatke();			// Blank the picture at a frame boundary.
	vic.ctrl1 = 0x0B;
	while (zaslona)
	{
		zaslona--;
		krok_gry();
	}
	tlo_wszystko();
	spr_geo = tlo_geo;
	sprajty_klatka();
	plan_wydaj();
	czekaj_klatke();			// This plan is already on screen.
	spr_brak = 0;
	vic.ctrl1 = 0x1B;
}

void petla_start(void)
{
	u8 c, tlo_pominiete = 0;

	// Cartridge startup skips KERNAL initialisation. The IRQ enters through $0314.
	__asm { sei }
	mmap_set(MMAP_ROM);
	eflash.control = EFCTRL_GAME | EFCTRL_EXROM | EFCTRL_MODE;	// Enable the 16 KiB cartridge window and turn the LED off.
	BANK_USTAW(BANK_GRA);
	cia_init();				// Configure the CIA ports, stop timers and mask interrupts.
	*(void **)0x0318 = nmi_pusty;		// KERNAL routes RESTORE through $0318.
	*(void **)0xfffa = nmi_pusty;		// The write reaches RAM underneath the KERNAL.
	*(void **)0xfffe = nmi_pusty;		// Install the RAM IRQ vector before starting the raster driver.
	vic.intr_enable = 0;
	vic.ctrl1 = 0x0B;			// Keep the display off during setup.

	// Clear game RAM. Sprite initialisation copies the images from bank 4 to $e000.
	memset(RAM_AUTOMATU_C64, 0, RAM_AUTOMATU_ROZMIAR);

	// Video, raster interrupts, sprites and input
	vic.color_border = VCOL_BLACK;
	ekran_init();
	vic.ctrl1 = 0x0B;			// vic_setmode enables the picture. Blank it again.
	vic.memptr = TLO_D018_A;
	tlo_init(0);
	sprajty_init();
	wejscie_init();
	dzwiek_init();
	automat_start();
	sprajty_irq_start();			// KERNAL IRQ entry at $ff48.
	__asm { cli }				// Reveal the picture after the initial scene has been drawn.
	zaslona = ZASLONA_START;
	for (;;)
	{
		if (zaslona)
			zaslona_krok();

		// Process input, game logic and queued events.
		krok_start();
		krok_gry();
		if (zaslona)
			continue;

		// Build the sprite plan from the new object buffer. If the previous plan is still
		// waiting, draw the background first.
		spr_geo = tlo_geo;
		sprajty_klatka();
		c = spr_gotowy;
		if (c == 0xff)
			sprajty_wydaj();

		// Defer background work at most three times in a row. Without a spare frame, update the
		// essential tiles first.
		if (petla_czas() < TLO_CZAS_START || ++tlo_pominiete == 4)
		{
			tlo_oszczednie = c == 0xff && tlo_pominiete != 4;
			tlo_klatka();
			tlo_pominiete = 0;
		}

		// Publish one plan per display frame.
		if (c != 0xff)
			plan_wydaj();

		// For a missed plan, run up to three logic ticks without drawing. The IRQ updates
		// spr_brak independently.
		if (spr_brak)
		{
			u8 n = 3;
			petla_spoznienia++;
			while (n && !zaslona && spr_brak)
			{
				__asm volatile { dec spr_brak }
				krok_gry();
				n--;
			}
			if (!n)
				spr_brak = 0;
		}
	}
}
