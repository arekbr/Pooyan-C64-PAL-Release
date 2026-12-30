// Attract substate 7. Prepare the forest and bring on the cast.
// ROM $7442-$7637
#include "pamiec.h"
#include "procedury.h"

#define ZAPISZ16(a, v)	{ u16 v16_ = (v); MEM(a) = (u8)v16_; MEM((a) + 1) = (u8)(v16_ >> 8); }

static void atrakcja_7_stan0_przygotuj(void)	// $744E  Set up the streams and screen destinations.
{
	scena_licznik_wierszy = 0;
	ZAPISZ16(A_scena_zrodlo_kody, T_scena_dzien_w_lesie_kafle);		// $43E1
	ZAPISZ16(A_scena_zrodlo_atrybuty, T_scena_dzien_w_lesie_atrybuty);	// $4AF0
	ZAPISZ16(A_scena_cel_kody, A_videoram + 0x042);
	ZAPISZ16(A_scena_cel_atrybuty, A_colorram + 0x042);
	atrakcja7_stan++;
}

static void atrakcja_7_stan1_rysuj(void)	// $7517  Draw 28 rows of attributes and then the codes. Start tune 15.
{
	scena_rysuj_wiersz();
	if (++scena_licznik_wierszy != 0x1C)
		return;
	u8 a = wilki_atak_wskazniki;		// Pass 0 supplies colours and pass 1 supplies codes.
	wilki_atak_wskazniki++;
	scena_licznik_wierszy = a;
	if (a == 0)
		return;
	atrakcja7_stan++;
	zagraj_utwor_15();
}

// Link the next character in xi to a balloon in yi. Return 1 to stop the search.
static u8 atrakcja_7_postac_utworz(void)	// $7595
{
	if ((f_aktywny[xi] | f_zawieszony[xi]) & 1)
		return 0;
	f_aktywny[xi] = 1;
	f_a_ul[xi] = 0;
	f_b_ul[xi] = 0;
	f_a[xi] = 0x15;
	f_b[xi] = 0x1E;
	if (przerywnik_liczba_par >= 2)
	{
		f_a_ul[yi] = 0;
		f_b_ul[yi] = 0;
		f_a[yi] = 0x14;
		f_b[yi] = 0x1E;
		u8 a = TABN(tab_atrakcja_7_wzor_balonu, atrakcja7_licznik_balonow);	// RST $20.
		f_z23[yi] = a;
		u16 de = SLOWOK(5657, (u8)(a << 1));		// Look up the animation pointer.
		f_anim_lo[yi] = (u8)de;
		f_anim_hi[yi] = (u8)(de >> 8);
		f_pred_plus[yi] = 0x18;
		f_aktywny[yi] = 1;
		atrakcja7_licznik_balonow++;
	}
	f_pred_plus[xi] = 0x18;			// Character without a balloon at $75e8.
	u8 a = przerywnik_liczba_par;
	if (a >= 2)
		a = 2;
	przerywnik_odliczanie_a = TABN(tab_atrakcja_7_odstepy, a);
	przerywnik_liczba_par++;
	obiekt_ustaw_animacje((przerywnik_liczba_par >= 3) ? T_anim_przerywnik_swinka_marsz : T_anim_przerywnik_pochod_postac);
	f_licznik[yi] = (u8)(przerywnik_liczba_par << 2);		// IY + 17.
	return 1;
}

void atrakcja_7_wypusc_postac(void)	// $756D  Release up to eight characters as the timer expires.
{
	if (przerywnik_odliczanie_a != 0)
	{
		przerywnik_odliczanie_a--;
		return;
	}
	if (przerywnik_liczba_par == 8)
		return;
	xi = OB_WILKI;
	yi = OB_BALONY;
	for (u8 b = 8; b != 0; b--)
	{
		if (atrakcja_7_postac_utworz())
			return;
		xi++;
		yi++;
	}
}

static void atrakcja_obiekty_krok_wspolny(u8 b)	// $7627  Advance B objects at $8ae0, stopping on a return value of 1.
{
	xi = OB_WILKI;
	do
	{
		if (atrakcja_postac_automat())
			return;
		xi++;
	}
	while (--b);
}

void atrakcja_obiekty_8_krok(void)		// $7625  Eight objects.
{
	atrakcja_obiekty_krok_wspolny(8);
}

void atrakcja_obiekty_14_krok(void)		// $7621  Fourteen objects.
{
	atrakcja_obiekty_krok_wspolny(14);
}

static void atrakcja_7_stan2_akcja(void)	// $755D  Update characters, scenery, flashing tiles and sprites.
{
	atrakcja_7_wypusc_postac();
	atrakcja_obiekty_14_krok();
	scenografia_animuj_przerywnik();
	atrakcja_7_znaki_migaja();
	obiekty_do_sprajtow();
}

void atrakcja_7_las_scena(void)			// $7442  The low two bits select setup, drawing or action.
{
	switch (atrakcja7_stan & 0x03)
	{
	case 0: atrakcja_7_stan0_przygotuj(); break;
	case 1: atrakcja_7_stan1_rysuj(); break;
	case 2: atrakcja_7_stan2_akcja(); break;
	}
}
