// Player labels, screen erasure and conversion of objects to sprite records.
// ROM $0254-$039A
#include "pamiec.h"
#include "procedury.h"

#define VRAM(off)	(*ZAPIS(0x8400 + (u16)(off)))

static void kasuj_trzy_znaki(u16 hl)		// $02B1  Blank HL, HL-$20 and HL-$40.
{
	*ZAPIS(hl) = 0x10;
	*ZAPIS(hl - 0x20) = 0x10;
	*ZAPIS(hl - 0x40) = 0x10;
}

static void rysuj_up(u16 hl)			// $02AA  Write UP below the player number. Text advances by -$20.
{
	*ZAPIS(hl - 0x20) = 0x25;
	*ZAPIS(hl - 0x40) = 0x20;
}

void bezczynnosc(void)				// $0254
{
	u8 b = licznik_klatek;
	u16 hl;
	if (b & 0x0F)
		return;
	if (!tryb_gry)
		return;
	if (tryb_dwoch_graczy)
	{
		*ZAPIS(0x84E0) = 0x02;		// '2'
		rysuj_up(0x84E0);
	}
	else
	{
		kasuj_trzy_znaki(0x84E0);
		// The three erases overlap. Together they cover $8521 through $8461 in steps of $20.
		for (u8 i = 0; i < 7; i++)
			*ZAPIS(0x8521 - 0x20 * (u16)i) = 0x10;
	}
	*ZAPIS(0x8740) = 0x01;			// '1'
	rysuj_up(0x8740);
	hl = gracz_biezacy == 0 ? 0x8740 : 0x84E0;	// Test the whole player byte.
	if (!(b & 0x10))
		return;
	if (!(tryb_gry & 1))
		return;
	kasuj_trzy_znaki(hl);			// Blink the active label.
}

void zeruj_sprajty_i_obiekty(void)		// $02B9  Clear the sprite buffer at $8840 and all but the last nine object bytes.
{
	u8 *p = ZAPIS(0x8840);
	for (u8 i = 0; i < 0x60; i++)
		p[i] = 0;
	ob_zeruj(0, 23);			// $8A80-$8C97
	for (u8 q = 0; q < 15; q++)		// Slot 23, fields 0 through 14 ($8ca8-$8cb6).
		f_ob[q][23] = 0;
}

void wymaz_ekran_start_hl(u16 hl)		// $02E6
{
	*ZAPIS(0x880B) = (u8)hl;
	*ZAPIS(0x880C) = (u8)(hl >> 8);
	wymaz_licznik = 0x20;
}

void wymaz_ekran_start(void)			// $02E3
{
	wymaz_ekran_start_hl(0x8402);
}

u8 wymaz_ekran_krok(u8 b)			// $02CE  Clear B cells, then advance by $20. Return Z when the count reaches zero.
{
	zaslona = ZASLONA_KROKI;
	u16 hl = MEM16(0x880B);
	u16 n = b ? b : 256;			// RST $10 treats B=0 as 256 bytes.
	u8 *p = ZAPIS(hl);
	for (u16 i = 0; i < n; i++)
		p[i] = 0x10;
	hl += n + (u8)(0x20 - b);
	*ZAPIS(0x880B) = (u8)hl;
	*ZAPIS(0x880C) = (u8)(hl >> 8);
	wymaz_licznik--;
	return wymaz_licznik == 0;
}

u8 zeruj_i_wymaz_krok(void)			// $02C9
{
	zeruj_sprajty_i_obiekty();
	return wymaz_ekran_krok(0x1D);
}

// Copy object positions to the sprite buffer at $8840.

// Copy object i to slot s. Unrolling leaves constant addresses in this hot path.
#define BUF(s, p)	MEM(0x8840 + 4 * (s) + (p))
#define CALKOWITE(s, i)	BUF(s, 0) = f_b[i]; BUF(s, 1) = f_atr[i]; BUF(s, 2) = f_a[i]; BUF(s, 3) = f_kod[i];	// $032A

// $0343  Position equals (integer << 3
// fraction >> 5) - 8. The lookup already includes the subtraction.
#define PC1(v)	(u8)(((v) << 3) - 8)
#define PC8(v)	PC1(v), PC1(v + 1), PC1(v + 2), PC1(v + 3), PC1(v + 4), PC1(v + 5), PC1(v + 6), PC1(v + 7)
#define PC32(v)	PC8(v), PC8(v + 8), PC8(v + 16), PC8(v + 24)		// Repeat every 32 entries.
#define PU8(v)	v, v, v, v, v, v, v, v
#define PU32(v)	PU8(v), PU8(v), PU8(v), PU8(v)
static const u8 poz_calk[256] = { PC32(0), PC32(0), PC32(0), PC32(0), PC32(0), PC32(0), PC32(0), PC32(0) };
static const u8 poz_ulam[256] = { PU32(0), PU32(1), PU32(2), PU32(3), PU32(4), PU32(5), PU32(6), PU32(7) };

static void sprajty_odbij_ekran_odwrocony(void)	// $0378  Flip both axes around 240, invert bits 6 and 7 and clear bits 4 and 5.
{
	u8 *p = ZAPIS(0x8840);
	for (u8 k = 0; k < 24; k++, p += 4)
	{
		p[0] = (u8)(0xF0 - p[0]);
		p[1] = ((p[1] & 0xC0) ^ 0xC0) | (p[1] & 0x0F);
		p[2] = (u8)(0xF0 - p[2]);
	}
}

void sprajty_korekta_ostatniego_slotu(u16 hl)	// $0320  Decrement the last coordinate and mirror it for a flipped screen.
{
	(*ZAPIS(hl))--;
	if (odwroc_ekran_flaga == 0)
		sprajty_odbij_ekran_odwrocony();
}

void obiekty_do_sprajtow(void)			// $02EF  Slots 2 and 3 hold the arrows. The two basket pieces move to slots 22 and 23.
{
	CALKOWITE(0, 0)
	CALKOWITE(1, 1)
	CALKOWITE(2, 22)
	CALKOWITE(3, 23)
#ifndef HOST
#pragma unroll(full)
#endif
	for (u8 i = OB_WILKI; i < OB_WILKI + 18; i++)	// Slot and object numbers match here.
	{
		BUF(i, 0) = poz_calk[f_b[i]] | poz_ulam[f_b_ul[i]];
		BUF(i, 1) = f_atr[i];
		BUF(i, 2) = poz_calk[f_a[i]] | poz_ulam[f_a_ul[i]];
		BUF(i, 3) = f_kod[i];
	}
	CALKOWITE(22, 2)
	CALKOWITE(23, 3)
	xi = 4;					// IX points to $8ae0 on return.
	(*ZAPIS(0x8898))--;
	sprajty_korekta_ostatniego_slotu(0x889C);
}
