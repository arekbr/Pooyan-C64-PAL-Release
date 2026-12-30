// Wolf waves, launch order and lanes for moving objects.
// ROM $50F1-$59E7
#include "pamiec.h"
#include "procedury.h"

#define O(f, i)		(f_##f[i])
#define WOLNY(i)	(!(O(aktywny, i) | O(zawieszony, i)))
#define SLW(h, i)	SLOWO_R((u16)(h) + (u8)((i) << 1))	// Read a word at h plus twice the index, with an eight-bit offset.
#define W16(a, v)	{ *ZAPIS(a) = (u8)(v); *ZAPIS((a) + 1) = (u8)((u16)(v) >> 8); }

// Pack patterns ($57c3-$5834)
static void wilk_wzor_przeladuj(void)		// $57FA  Set $8d46 and load three pattern counts at $8d47 through $8d49.
{
	u16 tab;
	u8 a;
	wilk_wzor_nr_w_grupie = 1;
	if (numer_rundy & 1)
	{
		a = (u8)(wilki_poziom_dodatkowy + poziom_trudnosci);
		if (a >= 0x20)
			a = 0x1F;
		tab = 0x5922;
	}
	else
	{
		a = numer_rundy;
		if (a >= 0x20)
			a = 0x1F;
		tab = 0x5985;
	}
	const u8 *p = ROMW(tab + (u8)(a + a + a));
	MEM(0x8D47) = p[0];
	MEM(0x8D48) = p[1];
	MEM(0x8D49) = p[2];
}

static void wilk_wzor_z_kolejki(void)		// $57C6  Pick a variant from the counters and refill as needed.
{
	u8 nr = wilk_wzor_nr_w_grupie;
	if (nr == 0 || nr >= 7)
		wilk_wzor_przeladuj();			// Restart the pattern with index 1.
	wilk_wzor_nr_w_grupie++;
	if (MEM(0x8D47))
	{
		MEM(0x8D47)--;
		O(z19, xi) = 2;
		O(z22, xi) = 1;
	}
	else if (MEM(0x8D48))
	{
		MEM(0x8D48)--;
		O(z19, xi) = 1;
		O(z22, xi) = 0xC1;
	}
	else if (MEM(0x8D49))
	{
		MEM(0x8D49)--;
		O(z22, xi) = 0x41;
	}
}

static void wilk_ostatni_w_rundzie(void)	// $5835
{
	if (wilk_ostatni_flaga)
	{
		wilk_wzor_z_kolejki();
		return;
	}
	wilk_ostatni_flaga = 1;
	O(spec, xi) = 1;
	O(z19, xi) = 3;
	O(z22, xi) = 1;
	O(typ, xi) = 2;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_c);
}

void wilk_wzor_grupy(u8 b)			// $57C3  B=1 selects the last wolf.
{
	if ((u8)(b - 1) == 0)
		wilk_ostatni_w_rundzie();
	else
		wilk_wzor_z_kolejki();
}

// Wolf setup and release
static void wilk_inicjuj(u8 c_we, u8 e)		// $5733  Set up slot xi and end the search.
{
	u8 c, a;
	u16 tab;
	O(aktywny, xi) = 1;
	O(stan, xi) = 3;
	O(a, xi) = e;
	O(a_ul, xi) = 0;
	O(b_ul, xi) = 0;
	O(b, xi) = 0;
	O(flagi, xi) = 0;
	O(typ, xi) = 1;
	O(spec, xi) = 0;
	tab = (numer_rundy & 1) ? 0x58E0 : 0x5902;	// Choose the movement table by round parity.
	c = dip_trudnosc;
	if (c >= 3)
		c = 3;
	if (zycia_gracza >= 4)
		c = (u8)(c + wilki_poziom_dodatkowy);
	if (!(numer_rundy & 1) && wilki_pozostale < 3)	// End of round adjustment at $57b4.
	{
		a = wilki_dobiegle_licznik;
		if (a >= 0x0C)
			c = (u8)(c + a - 0x0C);
	}
	c = (u8)(c + numer_rundy);
	if (c >= 0x20)
		c = 0x1F;
	a = R(tab + c);
	O(pred_plus, xi) = a;
	O(pred_minus, xi) = (u8)(0 - a);
	obiekt_ustaw_animacje(T_anim_wilk_bieg_a);
	tab = (numer_rundy & 1) ? 0x589B : 0x58C0;	// Choose the delay by round parity.
	opoznienie_wypuszczania = R(tab + c);
	wilki_zywe++;
	wilk_wzor_grupy(c_we);
}

u8 wilk_slot_wolny_inicjuj(u8 c, u8 e)		// $572B  A set low bit in either status byte means busy. Return 1 after filling a slot.
{
	if ((O(aktywny, xi) | O(zawieszony, xi)) & 1)
		return 0;
	wilk_inicjuj(c, e);
	return 1;
}

static void wilk_wypusc_parzysta(void)		// $5871
{
	poziom_trudnosci = numer_rundy;
	if (wilki_pozostale <= wilki_zywe)		// Stop on equality or borrow.
		return;
	if (wilki_zywe >= 6)
		return;
	wilk_ostatni_flaga = 1;
	for (u8 k = 0; k < 6; k++)
	{
		xi = OB_WILKI + k;
		if (wilk_slot_wolny_inicjuj(0xFF, 0x04))
			return;
	}
}

void wilk_wypusc_kolejnego(void)		// $56E8
{
	if (opoznienie_wypuszczania)
	{
		opoznienie_wypuszczania--;
		return;
	}
	if (!(numer_rundy & 1))
	{
		wilk_wypusc_parzysta();
		return;
	}
	if (wilki_pozostale <= wilki_zywe)		// Stop on equality or borrow.
		return;
	u8 c = (u8)(wilki_pozostale - wilki_zywe);
	u8 b = poziom_trudnosci;
	b = (b >= 3) ? 6 : (u8)(b + 4);
	if (wilki_zywe >= b)
		return;
	for (u8 k = 0; k < 6; k++)
	{
		xi = OB_WILKI + k;
		if (wilk_slot_wolny_inicjuj(c, 0x1D))
			return;
	}
}

// Waves ($5146-$53a5)
void fala_wyzwalacz(void)			// $5150
{
	if (fala_prog)
		return;
	u16 hl = SLW(0x519A, numer_rundy & 0x0F);	// Threshold and pattern pairs for this round.
	u8 a = wilki_pozostale;
	if (a < 7)
		return;
	for (;;)
	{
		u8 p = R(hl);
		if (a == p)
			break;
		if (a > p)				// Return when carry is clear.
			return;
		hl += 2;
	}
	fala_prog = a;					// $516F  Arm the wave.
	u8 b = R(hl + 1);
	fala_wzor = b;
	u16 de = SLW(0x5264, b);			// Delay table.
	fala_odliczanie = R(de);
	de++;
	W16(0x8D71, de);
	de = SLW(0x52B0, b);				// Starting positions.
	W16(0x8D6F, de);
	fala_indeks_wilka = 0;
	fala_zliczanie_zablokowane = 0;
}

void fala_start_i_zabezp(void)			// $52F6
{
	if (!fala_prog)
		return;
	if (fala_wolne_sloty)
		return;
	u8 c = 0;
	for (u8 i = OB_WILKI; i < OB_WILKI + 6; i++)
		if (WOLNY(i))
			c++;
	if (c < 4)
		return;
	fala_wolne_sloty = c;
}

u8 fala_wilk_do_slotu(void)			// $5374  On success, stop looking for an empty slot.
{
	if (!WOLNY(xi))
		return 0;
	fala_wilki_wstawione++;
	O(aktywny, xi) = 1;
	u8 e = (numer_rundy & 1) ? 0x1D : 0x04;
	wilk_inicjuj(0xFF, e);				// $53A0  Initialise a wolf in the wave.
	O(typ, xi) = (u8)(R(0x53A6 + fala_wzor) | O(typ, xi));
	return 1;
}

void fala_wypusc_wilka(void)			// $5334
{
	if (!fala_wolne_sloty)
		return;
	u16 de = MEM16(0x8D71);
	u8 a = R(de);
	if (a == 0xFF)
	{
		if (wilki_pozostale >= fala_prog)
			return;
		fala_prog = 0;
		fala_wolne_sloty = 0;
		opoznienie_wypuszczania = 0;
		return;
	}
	fala_odliczanie--;
	if (fala_odliczanie)
		return;
	fala_odliczanie = a;				// $535B  Reload the next list entry.
	de++;
	W16(0x8D71, de);
	for (u8 k = 0; k < 6; k++)
	{
		xi = OB_WILKI + k;
		if (fala_wilk_do_slotu())
			return;
	}
}

void fala_krok(void)				// $5146
{
	fala_wyzwalacz();
	fala_start_i_zabezp();
	fala_wypusc_wilka();
}

// Single special object in the even round ($53b0)
void obiekt_c30_jednorazowy(u8 a)
{
	if (!a)
		return;
	if (c30_jednorazowy_wypuszczony)
		return;
	if (licznik_klatek2)
		return;
	c30_jednorazowy_wypuszczony = 1;
	xi = OB_SPECJALNE;
	a = R(0x5902 + 1);				// Second entry in the movement table.
	O(pred_plus, xi) = a;
	O(pred_minus, xi) = (u8)(0 - a);
	O(aktywny, xi) = 1;
	O(stan, xi) = 0x0B;
	O(a_ul, xi) = 0;
	O(a, xi) = 4;
	O(b_ul, xi) = 0;
	O(b, xi) = 0;
	wilk_wiersz_celu = 0xFF;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_e);
	a = (u8)((numer_rundy >> 1) + 1);
	if (a >= 7)
		a = 6;
	c30_wariant = a;
	c30_rzut_interwal = R(0x5407 + a);		// Delay for the object at $8c30.
}

// Lanes ($540d-$55d3)
void tor_inicjuj_obiekt(void)			// $5433  xi selects the object assigned to this lane.
{
	if (!WOLNY(xi))
		return;
	O(aktywny, xi) = 1;
	O(stan, xi) = 0;
	O(b_ul, xi) = 0;
	O(a_ul, xi) = 0x60;
	O(a, xi) = 0x1B;
	O(anim_licz, xi) = 0;
	u8 c = tory_indeks_startu;
	O(b, xi) = R(0x55D4 + c);			// Starting coordinate.
	O(pred_minus, xi) = (u8)(0 - R(0x55D7 + c));	// Speed.
	u16 de = SLW(0x561F, c);			// Object type.
	u8 typ = R(de);
	O(z23, xi) = typ;
	de = SLW(0x5657, typ);				// The type in A indexes the animation table.
	O(anim_lo, xi) = (u8)de;
	O(anim_hi, xi) = (u8)(de >> 8);
	O(licznik, xi) = 0x40;
	obiekt_krok_animacji();
	tory_indeks_startu = (u8)(c + 1);
}

void tory_inicjuj_rundy(void)			// $540D
{
	if (!(numer_rundy & 1))
		return;
	for (u8 i = 0; i < 6; i++)
	{
		MEM(0x8D01 + i) = 0;
		MEM(0x8D11 + i) = 0;
	}
	for (u8 k = 0; k < 3; k++)
	{
		xi = OB_SPECJALNE + k;
		tor_inicjuj_obiekt();
	}
}

void tor_ustaw_obiekt(u8 b)			// $5489  B selects the lane. Store the type in field 23 of slot xi before returning.
{
	u8 c = O(z23, xi);
	O(aktywny, xi) = 1;
	O(stan, xi) = 0;
	O(b_ul, xi) = 0;
	O(a_ul, xi) = 0x60;
	O(a, xi) = 0x1B;
	O(b, xi) = b;
	obiekt_ustaw_animacje(SLW(0x5657, c));
	O(licznik, xi) = 0x40;
	u8 r = numer_rundy & 7;
	u8 v = R(0x55D7 + c + (u8)(r + r + r));		// Type 3 in round 7 reads just past the speed table into the next data block.
	O(pred_minus, xi) = (u8)(0 - v);
}

void tor_0b_spawn(void)				// $54C5  Object at $8c30.
{
	u8 r = numer_rundy;
	if (r < 4)
	{
		u8 d = dip_trudnosc;
		if (r < 2)
		{
			if (d < 3)
				return;
		}
		else if (d < 2)
			return;
	}
	licznik_toru_0b--;
	if (licznik_toru_0b)
		return;
	licznik_toru_0b = R(0x55EF + (ram_8D12 & 0x0F));	// Interval for lane $0b.
	ram_8D12++;
	xi = OB_SPECJALNE;
	if (WOLNY(xi))
	{
		O(z23, xi) = R(0x5637 + (ram_8D12 & 0x0F));	// Read the type after incrementing.
		tor_ustaw_obiekt(0x0B);
	}
}

void tor_0f_spawn(void)				// $5519  Object at $8c48.
{
	if (numer_rundy < 2 && dip_trudnosc < 2)
		return;
	licznik_toru_0f--;
	if (licznik_toru_0f)
		return;
	licznik_toru_0f = R(0x55FF + (ram_8D13 & 0x0F));	// Interval for lane $0f.
	ram_8D13++;
	xi = OB_RZUCANE;
	if (WOLNY(xi))
	{
		O(z23, xi) = R(0x5647 + (ram_8D13 & 0x0F));	// Type for lane $0f.
		tor_ustaw_obiekt(0x0F);
	}
}

void tor_13_spawn(void)				// $5564  Objects at $8c60 and $8c78.
{
	licznik_toru_13--;
	if (licznik_toru_13)
		return;
	licznik_toru_13 = R(0x560F + (ram_8D14 & 0x0F));	// Interval for lane $13.
	ram_8D14++;
	u8 n = 2;
	if (numer_rundy < 4)
	{
		u8 d = dip_trudnosc;
		if (!d)
			return;
		if (d < 4)
			n = 1;
	}
	for (u8 k = 0; k < n; k++)
	{
		xi = OB_RZUCANE + 1 + k;			// $8C60  Slot 20.
		if (WOLNY(xi))
		{
			O(z23, xi) = R(0x5627 + (ram_8D14 & 0x0F));	// Type for lane $13.
			tor_ustaw_obiekt(0x13);
			return;
		}
	}
}

// Advance the enemies once per tick ($511b).
void przeciwnicy_krok(u8 c)
{
	if (numer_rundy & 1)
	{
		tor_0b_spawn();
		tor_0f_spawn();
		tor_13_spawn();
		if (bonus_stage_flaga)
		{
			wilki_wypuszczanie();
			return;
		}
	}
	else
		obiekt_c30_jednorazowy(numer_rundy);
	fala_krok();
	if (fala_prog)
		return;
	wilk_wypusc_kolejnego();
}
