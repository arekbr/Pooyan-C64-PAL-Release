// Attract mode character animation and the transition to balloons.
// ROM $7638-$7706
#include "pamiec.h"
#include "procedury.h"

static u8 atrakcja_postac_marsz(void)		// $7644  March until B drops below 6, then put the whole group into state 1.
{
	if (f_aktywny[xi] == 0)
		return 0;
	obiekt_krok_animacji();
	u8 a = f_b_ul[xi] - f_pred_plus[xi];
	if (f_b_ul[xi] < f_pred_plus[xi])
		f_b[xi]--;
	f_b_ul[xi] = a;
	if (f_b[xi] >= 6)
		return 0;
	przerywnik_wilk_odliczanie = 0x20;
	for (u8 b = 14; b != 0; b--)		// Fourteen records starting at IX.
	{
		bajt_pisz(ADR_OB0 + 24 * xi + 2, 1);
		xi++;
	}
	return 1;				// End the outer loop.
}

static u8 atrakcja_postac_postoj(void)		// $7675  Keep animating during the pause before substate 8.
{
	obiekt_krok_animacji();
	if (przerywnik_wilk_odliczanie != 0)
	{
		przerywnik_wilk_odliczanie--;
		return 0;
	}
	for (u8 i = OB_WILKI; i < OB_WILKI + 8; i++)		// Set eight states to 2, starting at $8ae2.
		f_stan[i] = 2;
	for (u8 i = OB_BALONY + 2; i < OB_BALONY + 8; i++)	// Reset six states starting at $8ba2.
		f_stan[i] = 0;
	atrakcja8_licznik_balonow = 0;
	atrakcja_podstan = 8;
	return 1;				// End the outer loop.
}

u8 atrakcja_postac_automat(void)		// $7638  Walk, wait or idle. Return 1 to end the group update.
{
	switch (f_stan[xi] & 0x03)
	{
	case 0: return atrakcja_postac_marsz();
	case 1: return atrakcja_postac_postoj();
	case 2:					// $76A6  Idle.
		if (atrakcja8_flaga_pierwszy_kafel == 0)
			obiekt_krok_animacji();
		break;
	}
	return 0;
}

void atrakcja_7_znaki_migaja(void)		// $76AF  Swap tiles $3f and $46 at video RAM + $071 and + $0b1 every $17 ticks.
{
	if (przerywnik_odstep_pochodu != 0)
	{
		przerywnik_odstep_pochodu--;
		return;
	}
	przerywnik_odstep_pochodu = 0x16;
	przerywnik_migotanie_i_flaga++;
	u8 o = (przerywnik_migotanie_i_flaga & 1) ? 0 : 2;	// Pattern at $76e6 or $76e8.
	*ZAPIS(A_videoram + 0x071) = TABK(76E6, o);
	*ZAPIS(A_videoram + 0x0B1) = TABK(76E6, o + 1);
}

void atrakcja_8_balony_krok(void)	// $76F4  Update six balloons from $8ba0.
{
	for (xi = OB_BALONY + 2; xi < OB_BALONY + 8; xi++)
		atrakcja_balon_automat();
}

void atrakcja_8_balony(void)			// $76EA  Attract substate 8. Balloons, characters and sprite conversion.
{
	atrakcja_8_balony_krok();
	atrakcja_obiekty_8_krok();
	obiekty_do_sprajtow();
}
