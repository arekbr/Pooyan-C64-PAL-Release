// State 2 handles the start screen and initialises a new game.
// ROM $0C4E-$0E52
#include "pamiec.h"
#include "procedury.h"

void push_start_0_init(void)			// $0C5C  Start a 15-step wipe at video RAM + $42.
{
	flaga_zerowana_bez_odczytu = 0;
	tryb_gry = 0;
	wymaz_wskaznik = 0x42;
	MEM(A_wymaz_wskaznik + 1) = 0x84;
	wymaz_licznik = 0x0F;
	podstan_gry++;
	zeruj_sprajty_i_obiekty();
}

static void rysuj_dekoracje_push_start(void)	// $0CF8  Two columns of 12 characters, then their colours.
{
	const u8 *p = ROMW(0x0D2F);		// The record contains 24 characters, $ff, 24 attributes and $ee.
	u16 baza = 0x86A7;
	for (u8 faza = 0; faza < 2; faza++)
	{
		for (u8 kol = 0; kol < 2; kol++)
			for (u8 r = 0; r < 12; r++)
				*ZAPIS(baza + kol - 0x20 * r) = *p++;
		p++;				// End of characters or attributes.
		baza = 0x82A7;
	}
}

void push_start_1_wymaz(void)			// $0C77  Clear two strips per tick for 15 ticks before drawing the Start and bonus text.
{
	u16 hl = MEM16(A_wymaz_wskaznik);
	u8 *w = ZAPIS(hl);
	for (u8 i = 0; i < 29; i++)
	{
		w[i] = 0x10;
		w[32 + i] = 0x10;
	}
	hl += 64;
	MEM(A_wymaz_wskaznik) = (u8)hl;
	MEM(A_wymaz_wskaznik + 1) = (u8)(hl >> 8);
	if (--wymaz_licznik != 0)
		return;
	podstan_gry++;
	gracz_biezacy = ustaw_kolory_kolumn(T_kolory_high_score_i_push_start);	// $0CAE  The colour loop leaves $1f in A.
	pokaz_kredyty_lub_free_play();
	rysuj_dekoracje_push_start();
	kolejka_wstaw(6, 0x01);			// 'PUSH START BUTTON'
	kolejka_wstaw(6, 0x11);			// '(c) KONAMI 1982'
	kolejka_wstaw(6, 0x16);			// '1ST BONUS AFTER'
	kolejka_wstaw(6, (dip_bonus_zycia & 1) ? 0x28 : 0x17);	// '30000 PTS' / '50000 PTS'
	kolejka_wstaw(6, (dip_bonus_zycia & 1) ? 0x29 : 0x2A);	// '70000 PTS' / 'AND BONUS EVERY 80000 PTS'
	zagraj_stop82_stop95();
}

void push_start_2_kredyt(void)			// $0D61  Display the number of players available for this credit count.
{
	if (kredyty == 0)
		return;
	kolejka_wstaw(6, (kredyty == 1) ? 0x18 : 0x19);	// 'ONE PLAYER ONLY' / 'ONE OR TWO PLAYERS'
	kolejka_wstaw(3, 0);			// Refresh the score.
	stan_gry = 2;
}

// New game
void nowa_gra_inicjuj(void)			// $0E00  Reset $8900 through $89be, lives, difficulty and the screen wipe.
{
	podstan_gry = 0;
	czas_stop_gracz1 = 0;
	ram_89E2 = 0;
	ram_89E3 = 0;
	demo_autopilot_pozycja_a = 0;
	wypelnij_bajtami(0, 0xBF, A_poziom_trudnosci);
	ram_8948 = liczba_zyc_dip;
	ram_8988 = liczba_zyc_dip;
	ram_8941 = 0x20;
	ram_8981 = 0x20;
	blok_gracza_1 = dip_trudnosc;
	blok_gracza_2 = dip_trudnosc;
	wymaz_ekran_start();
	if (tryb_gry == 0)
		return;
	mieso_wlaczone = 0;
	mieso_stan = 0;
	mieso_lot_licznik = 0;
	mieso_lot_odcinek = 0;
}

void start_gry(u16 hl)				// $0DAB  L selects the player, H selects two-player mode.
{
	gracz_biezacy = (u8)hl;
	tryb_dwoch_graczy = (u8)(hl >> 8);
	pokaz_kredyty_lub_free_play();
	podstan_gry = 0;
	stan_gry = 3;
	tryb_gry = 1;
	odwroc_ekran_flaga = 1;
	kolejka_wstaw(6, 0x04);			// 'HIGH SCORE'
	nowa_gra_inicjuj();
	odliczanie_utworu_zakonczone = 0;
	MEM(0x8D22) = 0x20;
	kolejka_wstaw(4, 0);			// Reset player one's score.
	if (!(tryb_dwoch_graczy & 1))
		return;
	kolejka_wstaw(4, 1);			// Reset player two's score.
	wypelnij_bajtami(0, 0x0C, A_inicjaly_wskaznik_zapisu);	// Twelve bytes starting at $8e1f.
}

void start_dwoch_graczy(void)			// $0DA8  HL = $0100 selects player one in a two-player game.
{
	start_gry(0x0100);
}

static void start_brak_kredytu(void)		// $0DF4  With no credits, return to attract mode unless the substate is $0e.
{
	if (podstan_gry == 0x0E)
		return;
	stan_gry = 1;
}

static void start_jednego_gracza(void)		// $0DE4  Consume a credit and start a single-player game.
{
	if (kredyty == 0)
	{
		start_brak_kredytu();
		return;
	}
	kredyty--;
	start_gry(0);
}

void push_start_przycisk(void)			// $0D78  Check the two Start bits of IN0.
{
	u8 a = wejscie_in0;
	if (a & 0x08)
	{
		start_jednego_gracza();
		return;
	}
	if (!(a & 0x10))
		return;
	if (kredyty < 2)			// A two-player game costs two credits.
		return;
	kredyty -= 2;
	start_dwoch_graczy();
}

void stan2_push_start(void)			// $0C4E  Check the button after the selected substate returns.
{
	switch (podstan_gry)
	{
	case 0: push_start_0_init(); break;
	case 1: push_start_1_wymaz(); break;
	case 2: push_start_2_kredyt(); break;
	}
	push_start_przycisk();
}
