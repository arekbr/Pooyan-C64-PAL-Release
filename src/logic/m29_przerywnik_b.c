// The second intermission shows wolves on balloons, the number of piglets taken and the parade.
// ROM $68F8-$6A97
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])
#define Y(f)		(f_##f[yi])
#define LICZNIK_FAZ	MEM(0x892C)	// Objects 0 and 1 are characters, 2 is the caption, 3 to 5 march past. Stop at 6.

static u8 pare_utworz(void)		// $6931  Link wolf xi and piglet yi. Return 1 on success.
{
	if ((X(aktywny) | X(zawieszony)) & 1)
		return 0;
	X(a_ul) = 0;
	X(b_ul) = 0;
	X(aktywny) = 1;
	Y(aktywny) = 1;
	X(a) = 0x15;
	X(b) = 0x1E;
	Y(a_ul) = 0x80;
	Y(b_ul) = 0xA0;
	Y(a) = 0x14;
	Y(b) = 0x1E;
	Y(kod) = 3;
	Y(atr) = 0x40;
	X(pred_plus) = 0x24;
	Y(pred_plus) = 0x24;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_b);
	przerywnik_odliczanie_a = 0x10;
	if (!przerywnik_liczba_par)		// Draw the captions and count with the first pair.
	{
		kolejka_wstaw(0x06, 0x25);	// Text $25, (C) KONAMI 1982.
		kolejka_wstaw(0x06, 0x0A);	// Text $0a, NBR OF PIGS TAKEN.
		u8 a = binarne_na_bcd(liczba_swinek_zabranych);
		MEM(0x863B) = a >> 4;		// Tens at video RAM + $23b and units one row above. Omit a leading zero.
		MEM(0x861B) = a & 0x0F;
		zagraj_utwor_06_09();
	}
	przerywnik_liczba_par++;
	return 1;
}

static void wypusc_pare(void)		// $6905
{
	if (przerywnik_odliczanie_a)
	{
		przerywnik_odliczanie_a--;
		return;
	}
	if (przerywnik_liczba_par == liczba_swinek_zabranych)
		return;
	if (przerywnik_liczba_par >= 8)
		return;
	xi = OB_WILKI;
	yi = OB_WILKI + 8;
	for (u8 b = 8; b; b--)
	{
		if (pare_utworz())
			return;
		xi++;
		yi++;
	}
}

static void para_krok(void)		// $69C6  Move the pair down the B axis in state 0.
{
	if (!X(aktywny))
		return;
	if (X(stan))
		return;
	obiekt_krok_animacji();
	u8 a = Y(b_ul);
	if (a < Y(pred_plus))
		Y(b)--;
	Y(b_ul) = (u8)(a - Y(pred_plus));
	a = X(b_ul);
	if (a < X(pred_plus))
		X(b)--;
	X(b_ul) = (u8)(a - X(pred_plus));
	a = X(b);
	if (a == 6)
	{
		if (!przerywnik_migotanie_i_flaga)	// Enable the parade once.
			przerywnik_migotanie_i_flaga++;
		return;
	}
	if (a >= 1)
		return;
	ob_zeruj(xi, 1);			// Below 1, release both 24-byte records.
	ob_zeruj(yi, 1);
}

static void pary_ruch(void)		// $69AD
{
	xi = OB_WILKI;
	yi = OB_WILKI + 8;
	for (u8 b = 8; b; b--)
	{
		para_krok();
		xi++;
		yi++;
	}
}

static u8 pochod_obiekt_utworz(void)	// $6A35  Return 1 after creating a parade object.
{
	if ((X(aktywny) | X(zawieszony)) & 1)
		return 0;
	X(a_ul) = 0;
	X(b_ul) = 0;
	X(zawieszony) = 1;
	X(stan) = 1;
	X(a) = 0x15;
	X(b) = 0x1E;
	X(pred_plus) = 0x28;
	przerywnik_odstep_pochodu = 0x10;
	u8 a = LICZNIK_FAZ;
	LICZNIK_FAZ++;
	u16 de;
	if (a == 2)
		de = T_anim_przerywnik_kod_15_1e;
	else if (a > 2)
		de = T_anim_przerywnik_kod_03_09_b;
	else
	{
		if (a)
			przerywnik_odstep_pochodu = 0x1C;
		de = T_anim_przerywnik_pochod_postac;
	}
	obiekt_ustaw_animacje(de);
	return 1;
}

static void pochod_wypusc(void)		// $6A0F
{
	if (!przerywnik_migotanie_i_flaga)
		return;
	if (LICZNIK_FAZ == 6)
		return;
	if (przerywnik_odstep_pochodu)
	{
		przerywnik_odstep_pochodu--;
		return;
	}
	xi = OB_WILKI;
	for (u8 b = 18; b; b--)
	{
		if (pochod_obiekt_utworz())
			return;
		xi++;
	}
}

static void pochod_ruch(void)		// $6A7F
{
	if (!przerywnik_migotanie_i_flaga)
	{
		if (przerywnik_liczba_par == 2 && !przerywnik_zabezp_obraz_zrobione)
			przerywnik_zabezp_obraz_zrobione = 1;
		return;
	}
	xi = OB_WILKI;
	for (u8 b = 18; b; b--)
	{
		przerywnik_b_pochod_obiekt();
		xi++;
	}
}

void przerywnik_b_krok(void)		// $68F8  One tick of the second intermission.
{
	wypusc_pare();
	pary_ruch();
	pochod_wypusc();
	pochod_ruch();
}
