// Each balloon stamps one 2 by 2 block of the title onto the screen.
// ROM $7707-$7911
#include "pamiec.h"
#include "procedury.h"

void atrakcja_balon_usun(void)		// $77C8  Clear fields 0 through 6 and 22. The sixth balloon waits $80 ticks in state 3.
{
	f_aktywny[xi] = 0;
	f_zawieszony[xi] = 0;
	f_stan[xi] = 0;
	f_a_ul[xi] = 0;
	f_a[xi] = 0;
	f_b_ul[xi] = 0;
	f_b[xi] = 0;
	f_z22[xi] = 0;
	if (f_z19[xi] < 5)
		return;
	f_zawieszony[xi] = 1;
	f_stan[xi] = 3;
	f_licznik[xi] = 0x80;
}

static void blok_2x2_zapisz_z_tabeli(u16 hl, const u8 *p)	// $780F  Place four bytes at HL, HL+1, HL+1-$20 and HL-$20.
{
	u8 *w = ZAPIS(hl);
	w[0] = p[0];
	w[1] = p[1];
	w[1 - 0x20] = p[2];
	w[-0x20] = p[3];
}

static u8 atrakcja_balon_st0_czeka(void)	// $771D  After the countdown, select a balloon and look up its block address.
{
	if (--f_licznik[xi] != 0)
		return 0;
	u8 n = atrakcja8_licznik_balonow;
	atrakcja8_licznik_balonow++;
	f_z19[xi] = n;
	f_z21[xi] = TABN(tab_blok_adresy_videoram, (u8)(n << 1));
	f_z22[xi] = TABN(tab_blok_adresy_videoram, (u8)((n << 1) + 1));
	f_pred_minus[xi] = 0xEC;		// Rising speed.
	f_stan[xi]++;
	return 1;				// Continue into state 1 at $7740 on the same tick.
}

static void atrakcja_balon_animacja_wybuchu(void)	// $776B  Field 23 selects the burst frame.
{
	u16 de = SLOWOK(41B1, (u8)(f_z23[xi] << 1));	// Burst patterns.
	obiekt_ustaw_animacje(de);
}

static void atrakcja_balon_st1_wznosi(void)	// $7740  Subtract $14 in fixed point each tick. Below row 9, burst with effect 5.
{
	obiekt_krok_animacji();
	u8 pm = f_pred_minus[xi];		// Local copies avoid repeated X to Y register substitutions in Oscar64.
	u8 b = (u8)(0 - pm);
	u8 ul = f_a_ul[xi];
	u8 cal = f_a[xi];
	if (ul < b)
		cal--;
	f_a[xi] = cal;
	f_a_ul[xi] = (u8)(ul + pm);
	if ((cal & 0x1F) >= 9)
		return;
	f_stan[xi]++;
	f_licznik[xi] = 0x18;
	zagraj_efekt_05();
	atrakcja_balon_animacja_wybuchu();
}

static void atrakcja_balon_st2_kafel(void)	// $7790  Draw one title letter, then its colour attributes.
{
	obiekt_krok_animacji();
	if (--f_licznik[xi] != 0)
		return;
	u16 hl = (u16)f_z21[xi] | ((u16)f_z22[xi] << 8);
	u16 de = SLOWOK(7821, (u8)(f_z19[xi] << 1));	// Character codes.
	blok_2x2_zapisz_z_tabeli(hl, ROMW(de));
	de = SLOWOK(7841, (u8)(f_z19[xi] << 1));	// Colour attributes.
	blok_2x2_zapisz_z_tabeli(hl - 0x400, ROMW(de));	// Colour RAM lies $400 below video RAM.
	atrakcja8_flaga_pierwszy_kafel = 1;
	atrakcja_balon_usun();
}

static void atrakcja_balon_st3_zabezp(void)	// $7881  Wait for field 17, clear the objects and return to substate 2.
{
	if (--f_licznik[xi] != 0)
		return;
	atrakcja_podstan = 2;
	wypelnij_bajtami(0, 0, ADR_OB0 + 24 * OB_WILKI);			// 256 bytes at $8ae0.
	wypelnij_bajtami(0, 0x37, ADR_OB0 + 24 * OB_WILKI + 256);	// Remaining 55 bytes.
	atrakcja_balon_usun();
}

void atrakcja_balon_automat(void)		// $7707  Count down, rise, stamp the letter and wait.
{
	if (!((f_aktywny[xi] | f_zawieszony[xi]) & 1))
		return;
	switch (f_stan[xi] & 0x03)
	{
	case 0:
		if (atrakcja_balon_st0_czeka())
			atrakcja_balon_st1_wznosi();
		break;
	case 1: atrakcja_balon_st1_wznosi(); break;
	case 2: atrakcja_balon_st2_kafel(); break;
	case 3: atrakcja_balon_st3_zabezp(); break;
	}
}
