// Wolf and balloon targets in the scoring demo.
// ROM $72CF-$7441
#include "pamiec.h"
#include "procedury.h"

#define BALON_CELU(i)	(ob_adr_lo[i] & 0x08)			// Bit 3 of the address distinguishes the alternating wolf and balloon records at $8ae0.

static void demo_cel_stan0_czeka(void)		// $733C  Check the projectile at $8c90 against a target cell.
{
	u8 a = (u8)(ram_8C96 >> 3);
	if (a != f_b[xi])
	{
		a++;
		if (a != f_b[xi])
			return;
	}
	a = (u8)((ram_8C94 >> 3) + 4);
	if (a != f_a[xi])
	{
		if (a < f_a[xi])
			return;
		if ((u8)(a - 5) >= f_a[xi])
			return;
	}
	f_stan[xi]++;				// Hit at $7366.
	if (BALON_CELU(xi))
	{
		obiekt_ustaw_animacje(T_anim_demo_cel_balon);	// Balloon release.
		f_pred_plus[xi] = 0x38;
		return;
	}
	obiekt_ustaw_animacje(0x4086);		// Use the first falling animation.
	f_pred_plus[xi] = 0x40;
	demo_punktacja_trafione++;
	if (demo_punktacja_numer_grupy != demo_punktacja_trafione)
		return;
	kolejka_wstaw(6, 0x30 + demo_punktacja_trafione);	// Text $31 for one wolf, $32 for two or $33 for a group.
}

static void demo_cel_stan1_ruch(void)		// $7395  Advance the animation and fixed-point height. Field 4 stores the integer and field 3 the fraction.
{
	obiekt_krok_animacji();
	if (!BALON_CELU(xi))			// A falling wolf gains height in screen coordinates.
	{
		u8 a = f_a_ul[xi] + f_pred_plus[xi];
		if (a < f_a_ul[xi])
			f_a[xi]++;
		f_a_ul[xi] = a;
		if (f_a[xi] >= 0x1D)		// Wolf off screen.
			f_stan[xi]++;
		return;
	}
	u8 a = f_a_ul[xi] - f_pred_plus[xi];	// A rising balloon moves towards smaller coordinates.
	if (f_a_ul[xi] < f_pred_plus[xi])
		f_a[xi]--;
	f_a_ul[xi] = a;
	if (f_a[xi] < 0x04)			// Balloon off screen.
		f_stan[xi]++;
}

static void demo_cel_stan2_usun(void)		// $73CE  Clear the record. After the last target, pause before erasing the caption.
{
	ob_zeruj(xi, 1);
	if (--demo_punktacja_cele_pozostale != 0)
		return;
	demo_punktacja_zwloka = 0x30;
}

void demo_cel_automat(void)			// $72CF  State 0 waits for a hit, 1 moves the object and 2 removes it.
{
	if (!((f_aktywny[xi] | f_zawieszony[xi]) & 1))
		return;
	switch (f_stan[xi])
	{
	case 0: demo_cel_stan0_czeka(); break;
	case 1: demo_cel_stan1_ruch(); break;
	case 2: demo_cel_stan2_usun(); break;
	}
}

void demo_punktacja_nowa_grupa(void)		// $72E1  Wait for the shot to leave. Groups 1 to 3 have two objects per hit. Group 4 ends the sequence.
{
	if (obiekty_pociski_gracza != 0)
		return;
	demo_punktacja_grupa_aktywna = 1;
	u8 n = ++demo_punktacja_numer_grupy;
	if (n == 4)
	{
		demo_punktacja_stan++;
		demo_punktacja_zwloka = 0x20;
		return;
	}
	n <<= 1;
	demo_punktacja_cele_pozostale = n;
	for (u8 i = 0; i < n; i++)		// Load four bytes per object at $730a.
	{
		u8 x = OB_WILKI + i;
		f_aktywny[x] = 1;
		f_b[x] = TABK(7409, 4 * i);
		f_atr[x] = TABK(7409, 4 * i + 1);
		f_a[x] = TABK(7409, 4 * i + 2);
		f_kod[x] = TABK(7409, 4 * i + 3);
		if (BALON_CELU(x))
			f_a_ul[x] = 0x80;
		f_b_ul[x] = 0x80;
	}
	demo_punktacja_stan = 0;		// B reaches zero at the end of the loop.
	demo_punktacja_trafione = 0;
}

void demo_punktacja_koniec_grupy(void)		// $73E3  Erase the group caption and wait $18 ticks before the next group.
{
	if (demo_punktacja_zwloka != 0)
	{
		demo_punktacja_zwloka--;
		return;
	}
	if (demo_punktacja_numer_grupy != 0)
		kolejka_wstaw(6, 0xB0 + demo_punktacja_numer_grupy);	// Erase text $30 + n by setting bit 7.
	demo_punktacja_zwloka = 0x18;
	demo_punktacja_grupa_aktywna = 0;
}

void demo_punktacja_stan2(void)			// $7421  Clear the objects and return to attract substate 7.
{
	if (demo_punktacja_zwloka != 0)
	{
		demo_punktacja_zwloka--;
		return;
	}
	wypelnij_bajtami(0, 9, A_lina_licznik_polowek);		// Nine bytes from $8f37.
	wypelnij_bajtami(0, 0x48, ADR_OB0 + 24 * OB_WILKI);	// Three object records at $8ae0.
	podstan_gry = 0;
	demo_autopilot_pozycja_a = 0;
	atrakcja_podstan = 7;			// Setting the substate alone does not switch the screen.
}
