// Event handlers for the life and icon strips, scores, text and credit counter.
// ROM $039B-$066C
#include "pamiec.h"
#include "procedury.h"

#define VRAM(off)	(*ZAPIS(0x8400 + (u16)(off)))

void zdarz_00_pasek_ikon(void)			// $039B  Fill eight cells from video RAM + $082 with icon $0c and trailing spaces.
{
	u8 n, i;
	u16 hl = 0x082;
	if (!tryb_gry)
		return;
	n = obiekty_mama + 1;
	if (n >= 8)
		n = 8;
	for (i = 0; i < 8; i++, hl += 0x20)
		VRAM(hl) = i < n ? 0x0C : 0x10;
}

void zdarz_01_zycia(void)			// $03C2  Draw up to five spare lives, starting at video RAM + $23f.
{
	u8 n, i;
	u16 hl = 0x23F;
	u8 z = zycia_gracza;
	if (!z)
		return;
	n = z - 1;
	if (n >= 5)
		n = 5;
	for (i = 0; i < 5; i++, hl -= 0x20)
		VRAM(hl) = i < n ? 0xB0 : 0x10;
}

// High scores ($03e9).

static void tabela_wpisy_wynikow(void)		// Ten three-byte BCD scores at $8a00. Each occupies six digits with two columns between entries.
{
	u8 w, ix = 0, c, hi;
	u16 hl = 0x1C7;
	for (w = 0; w < 10; w++, hl += 2)
	{
		u16 p = hl;
		c = *ZAPIS(0x8A00 + ix++);
		VRAM(p) = c & 0x0F;
		VRAM(p + 0x20) = c >> 4;
		c = *ZAPIS(0x8A00 + ix++);
		VRAM(p + 0x40) = c & 0x0F;
		VRAM(p + 0x60) = c >> 4;
		c = *ZAPIS(0x8A00 + ix++);
		VRAM(p + 0x80) = c & 0x0F;
		hi = c >> 4;
		if (hi)
			VRAM(p + 0xA0) = hi;
	}
}

static void tabela_czasow_gry_wpisy(void)	// $0457  Skip the frame byte and display minutes and seconds for each entry.
{
	u8 w, ix = 0, c, hi;
	u16 p = 0x067;
	for (w = 0; w < 10; w++, p += 2)
	{
		ix++;
		c = *ZAPIS(0x89C0 + ix++);
		VRAM(p) = c & 0x0F;
		VRAM(p + 0x20) = c >> 4;
		VRAM(p + 0x40) = 0x51;
		c = *ZAPIS(0x89C0 + ix++);
		VRAM(p + 0x60) = c & 0x0F;
		hi = c >> 4;
		if (hi)
			VRAM(p + 0x80) = hi;
	}
}

static void inicjaly_tabeli_wpisy(void)		// $0481  Ten sets of initials at $8e00. A zero selects character $40.
{
	u8 w, k, a;
	u16 p = 0x167;
	u8 ix = 0;
	for (w = 0; w < 10; w++, p += 2)
		for (k = 0; k < 3; k++)
		{
			a = *ZAPIS(0x8E00 + ix++);
			VRAM(p - 0x20 * (u16)k) = a ? a : 0x40;
		}
}

void rysuj_tekst(u8 a)				// $05B2  Command 6. Bit 7 erases. A period separates records and a question mark ends the string.
{
	u8 idx = (u8)(a << 1) & 0x7F;
	u8 kasuj = a & 0x80;
	u16 scr;
	const u8 *p;
	u8 c;
	p = ROMW((u16)TABN(tab_tekstow, idx) | ((u16)TABN(tab_tekstow, idx + 1) << 8));
	for (;;)
	{
		scr = (u16)p[0] | ((u16)p[1] << 8);
		p += 2;
#ifndef HOST
		u8 nr = napisy_ile, dl = 0;
		if (nr < NAPISY_N)			// A full queue leaves the text for the next column scan.
		{
			napis_lo[nr] = (u8)scr;
			napis_hi[nr] = (u8)(scr >> 8);
		}
#endif
		for (;;)
		{
			c = *p;
			if (c == 0x2E || c == 0x3F)
				break;
			*ZAPIS(scr) = kasuj ? 0x10 : c - 0x30;
			p++;
			scr -= 0x20;
#ifndef HOST
			dl++;
#endif
		}
#ifndef HOST
		if (nr < NAPISY_N)
		{
			napis_dl[nr] = dl;
			napisy_ile = nr + 1;
		}
#endif
		if (c == 0x3F)
			return;
		p++;
	}
}

void zdarz_02_tabela_wynikow(void)		// $03E9  Headings $1a through $24, followed by scores, times and initials.
{
	u8 t;
	for (t = 0x1A; t < 0x1A + 11; t++)
		rysuj_tekst(t);
	tabela_wpisy_wynikow();
	tabela_czasow_gry_wpisy();
	inicjaly_tabeli_wpisy();
}

// Scoring

static u16 wskaznik_wyniku_gracza(void)		// $0535  Current player's three-byte BCD score.
{
	return (gracz_biezacy & 1) ? 0x88A5 : 0x88A2;
}

static u8 bcd_cy;				// Carry between packed decimal bytes.

static u8 bcd_dodaj(u8 x, u8 y)			// Apply the Z80 decimal correction using half carry and carry.
{
	u8 s = x + y + bcd_cy;
	u8 diff = 0;
	u8 h = ((x & 0x0F) + (y & 0x0F) + bcd_cy) > 0x0F;
	u8 cy = (u8)(((u16)x + y + bcd_cy) > 0xFF);
	if (h || (s & 0x0F) > 9)
		diff |= 0x06;
	if (cy || s > 0x99)
	{
		diff |= 0x60;
		cy = 1;
	}
	bcd_cy = cy;
	return s + diff;
}

static u16 wynik_ix;				// IX holds the current video RAM offset.
static u8 wynik_c;				// Suppress up to four leading zeros.

static void rysuj_cyfre_wyniku(u8 a)		// $05A0  Use the low nibble for the next digit.
{
	a &= 0x0F;
	if (a)
		wynik_c = 0;
	else if (wynik_c)
	{
		a = 0x10;
		wynik_c--;
	}
	VRAM(wynik_ix) = a;
	wynik_ix -= 0x20;
}

void zdarz_05_pokaz_wynik(u8 a)			// $056B  Select player 1, player 2 or the high score.
{
	u16 hl;
	u8 b, v;
	if (a == 0)
	{
		hl = 0x88A4;
		wynik_ix = 0x381;
	}
	else if (a == 1)
	{
		hl = 0x88A7;
		wynik_ix = 0x121;
	}
	else
	{
		hl = 0x88AA;
		wynik_ix = 0x241;
	}
	wynik_c = 4;
	for (b = 0; b < 3; b++, hl--)
	{
		v = *ZAPIS(hl);
		rysuj_cyfre_wyniku(v >> 4);
		rysuj_cyfre_wyniku(v);
	}
}

void zdarz_04_zeruj_wynik(u8 a)			// $0552  Clear the selected score and redraw it.
{
	u16 hl = a == 0 ? 0x88A2 : a == 1 ? 0x88A5 : 0x88A8;
	*ZAPIS(hl) = 0;
	*ZAPIS(hl + 1) = 0;
	*ZAPIS(hl + 2) = 0;
	zdarz_05_pokaz_wynik(a);
}

static void nowy_rekord(void)			// $0525  Copy the new record before refreshing the high score.
{
	u16 de = wskaznik_wyniku_gracza();
	u8 i;
	for (i = 0; i < 3; i++)
		*ZAPIS(0x88A8 + i) = *ZAPIS(de + i);
	zdarz_05_pokaz_wynik(2);
}

void zdarz_03_dodaj_punkty(u8 a)		// $0496  Index zero uses $88ab. Other awards occupy three bytes each at $0501.
{
	u16 de = wskaznik_wyniku_gracza();
	u16 hl;
	u8 b, p, w, i;
	if (!(tryb_gry & 1))
		return;
	if (a == 0)
		hl = 0x88AB;
	else
		hl = (u16)(u8)(3 * a);			// Eight-bit table index.
	bcd_cy = 0;
	for (i = 0; i < 3; i++)
	{
		p = a == 0 ? *ZAPIS(hl + i) : R(T_tab_punktow + hl + i);
		*ZAPIS(de + i) = bcd_dodaj(*ZAPIS(de + i), p);
	}
	zdarz_05_pokaz_wynik(gracz_biezacy & 1);
	for (i = 0; i < 3; i++)				// Compare the most significant byte first.
	{
		w = *ZAPIS(de + 2 - i);
		b = *ZAPIS(0x88AA - i);
		if (w < b)
			return;
		if (w != b)
		{
			nowy_rekord();
			return;
		}
	}
}

// Credits

static u8 bcd_z_binarnego(u8 a)			// $0618  Convert values up to 99 into packed decimal.
{
	u8 t = 0;
	while (a >= 10)
	{
		a -= 10;
		t++;
	}
	return (u8)(t << 4) | a;
}

void zdarz_07_pokaz_kredyty(void)		// $05EE  Draw CREDIT and up to two digits. Suppress the leading zero.
{
	u8 a, b;
	rysuj_tekst(5);
	a = kredyty;
	if (a >= 0x63)
		a = 0x63;
	b = bcd_z_binarnego(a);
	if (b & 0xF0)
		VRAM(0x2BF) = b >> 4;
	VRAM(0x29F) = b & 0x0F;
}

void zdarz_08_kontrola_sumy(void)		// $0644  The C64 does not run the arcade balloon checksum.
{
}
