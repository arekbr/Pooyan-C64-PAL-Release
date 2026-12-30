// Parade, scenery, second-phase message and joystick input for the demo.
// ROM $6A98-$6DA5
#include "pamiec.h"
#include "procedury.h"

#define ZAPISZ16(a, v)	{ u16 v16_ = (v); MEM(a) = (u8)v16_; MEM((a) + 1) = (u8)(v16_ >> 8); }
#define demo_slad_licznik	MEM(0x8F3B)		// $8F3B  Arrow tracking timer at $7232.

// Second intermission parade
void przerywnik_b_pochod_ruch_obiektu(void)	// $6AA8  Advance the animation and reduce B by the speed. At zero switch to the end of the sequence.
{
	obiekt_krok_animacji();
	u8 a = f_b_ul[xi] - f_pred_plus[xi];
	if (f_b_ul[xi] < f_pred_plus[xi])
		f_b[xi]--;
	f_b_ul[xi] = a;
	if (f_b[xi] != 0)
		return;
	przerywnik_zabezp_obraz_zrobione = 0;
	f_stan[xi]++;
}

void przerywnik_b_pochod_obiekt(void)		// $6A98  Use the low two bits of state minus one for table $6aa4.
{
	if (f_zawieszony[xi] == 0)
		return;
	switch ((u8)(f_stan[xi] - 1) & 3)
	{
	case 0: przerywnik_b_pochod_ruch_obiektu(); break;
	case 1: przerywnik_koniec(); break;
	}
}

// Scenery
void scenografia_animuj_przerywnik(void)	// $6B13  Change the two background blocks every thirteen ticks.
{
	if (scenografia_odliczanie != 0)
	{
		scenografia_odliczanie--;
		return;
	}
	scenografia_odliczanie = 0x0C;
	u8 *licznik = ZAPIS(A_scenografia_odliczanie + 1);
	(*licznik)++;
	u16 de = (*licznik & 1) ? T_scenografia_wzor_parzysty1 : T_scenografia_wzor_parzysty0;
	u16 hl = kafle_rysuj_2x2(de, A_videoram + 0x0B4);
	hl += 0xFFA0;				// The second block starts $40 bytes before the first.
	kafle_rysuj_2x2(de, hl);
}

// The second-phase hint starts with a zero timer and normally stays hidden.
void demo_komunikat_druga_faza(void)		// $6B3B
{
	if (tryb_gry != 0)
		return;
	if (demo_komunikat_pokazany != 0)
		return;
	if (numer_rundy & 1)
		return;
	u8 a = demo_komunikat_odliczanie;
	if (a == 0)
		return;
	if (a != 1)
	{
		demo_komunikat_odliczanie--;
		return;
	}
	podstan_gry = 0x11;
	demo_komunikat_pokazany = 0x11;
	demo_komunikat_odliczanie = 0xFF;
	u8 *zapis = ZAPIS(A_demo_komunikat_zapis_wilkow);	// Save the two-byte object address and B for each wolf.
	for (u8 i = OB_WILKI; i < OB_WILKI + 11; i++)		// Eleven objects starting at $8ae0.
	{
		u8 a4 = f_a[i] & 0x1F;
		if (a4 < 0x06 || a4 >= 0x1A)
			continue;
		zapis[0] = ob_adr_lo[i];
		zapis[1] = ob_adr_hi[i];
		zapis[2] = f_b[i];
		f_b[i] = 0;			// Hide a wolf by clearing B.
		zapis += 3;
	}
	kolejka_wstaw(6, 0x2B);			// Three lines of text and two blanks.
	kolejka_wstaw(6, 0x2C);
	kolejka_wstaw(6, 0x2D);
	kolejka_wstaw(6, 0x2E);
	kolejka_wstaw(6, 0x2F);
	obiekty_do_sprajtow();			// Send the message and update sprites ($6bae).
}

void podstan17_komunikat_koniec(void)		// $6BB2  Restore the wolves and erase the hint when the timer expires.
{
	if (--demo_komunikat_odliczanie != 0)
		return;
	const u8 *zapis = ZAPIS(A_demo_komunikat_zapis_wilkow);
	for (u8 i = 0; i < 11; i++, zapis += 3)
		if (zapis[1] != 0)
			bajt_pisz((u16)(zapis[0] | (zapis[1] << 8)) + 6, zapis[2]);	// Field 6.
	podstan_gry = 4;
	kolejka_wstaw(6, 0xAB);			// Bit 7 erases the same text.
	kolejka_wstaw(6, 0xAC);
	kolejka_wstaw(6, 0xAD);
	kolejka_wstaw(6, 0xAE);
	kolejka_wstaw(6, 0xAF);
	obiekty_do_sprajtow();
}

// Demo controls
static void demo_sterowanie_gora(void)		// $6D0D  Set Up and release Down.
{
	mama_sterowanie = (mama_sterowanie | 0x04) & ~0x08;
}

static void demo_sterowanie_dol(void)		// $6D12  Set Down and release Up.
{
	mama_sterowanie = (mama_sterowanie | 0x08) & ~0x04;
}

static u8 demo_pocisk_kolizja(u8 p, u16 iy)	// $6C3F  Check the shot selected by IY against the basket at $8840.
{
	if (!(f_aktywny[p] & 1))
		return 0;
	u8 e = MEM(0x8840) + 0x10;
	u8 d = MEM(0x8842);
	u8 a = MEM(iy) + 0x20;
	u8 roznica = (u8)(a - e);
	if (a < e)
		roznica = (u8)(0 - roznica);
	if (roznica >= 0x18)
		return 0;
	u8 c = 0;
	a = MEM(iy + 2) + 0x08;
	roznica = (u8)(a - d);
	if (a < d)
	{
		c = 0xFF;
		roznica = (u8)(0 - roznica);
	}
	if (roznica >= 0x0E)
		return 0;
	demo_unik_aktywny = 1;
	a = MEM(0x8842);
	if (c != 0)				// A borrow at $6c7c puts the shot above the basket.
	{
		if (a >= 0xB6)			// Dodge upwards near the edge.
		{
			demo_sterowanie_gora();
			demo_unik_kierunek = 1;
			demo_unik_czas = 0x18;
			return 1;
		}
		if (a < 0x51)			// $6C9B
		{
			demo_sterowanie_dol();
			demo_unik_kierunek = 2;
			demo_unik_czas = 0x18;
			return 1;
		}
		demo_sterowanie_dol();		// $6C9F  Leave the direction free.
		return 1;
	}
	if (a >= 0x51)				// $6C8F  Move up without holding the direction.
	{
		demo_sterowanie_gora();
		return 1;
	}
	demo_sterowanie_dol();			// $6C93  Hold direction 2 to dodge downwards.
	demo_unik_kierunek = 2;
	demo_unik_czas = 0x18;
	return 1;
}

void demo_pociski_wilkow_szukaj(void)		// $6C18  Check three projectiles at $8be8 against sprites at $887c. Stand still when clear.
{
	for (u8 k = 0; k < 3; k++)
	{
		if (demo_pocisk_kolizja(OB_POCISKI + k, 0x887C + 4 * k))	// IY points to $887c + 4*k.
			return;			// End the search at the first threat.
	}
	mama_sterowanie &= ~0x0C;		// Clear both directions.
	demo_unik_aktywny = 0;
}

void demo_unik_pocisku_krok(void)		// $6BEE  Continue a dodge or look for the next threat.
{
	u8 a = demo_unik_kierunek;
	if (a == 0)
	{
		demo_pociski_wilkow_szukaj();
		return;
	}
	if (a == 1)
		demo_sterowanie_gora();
	else
		demo_sterowanie_dol();
	if (--demo_unik_czas != 0)
		return;
	demo_unik_kierunek = 0;
}

static void demo_cel_celuj(u8 c)		// $6D68  Move towards coordinate C or shoot.
{
	u8 b = MEM(0x8842);
	if (numer_rundy & 1)
		b += 0x14;
	else
		b -= 0x02;
	u8 a = ++strzal_historia_przycisku;
	u8 ster = 0;
	if ((a & 0x07) == 0)
	{
		a = b + 0x08;
		if (!(a < c) && (u8)(a - 0x10) < c)
			ster = 0x10;		// Simulate Fire with bit 4.
	}
	mama_sterowanie = ster;
	if (b == c)
		mama_sterowanie &= ~0x0C;	// Stop moving.
	else if (b < c)
		demo_sterowanie_dol();
	else
		demo_sterowanie_gora();
}

static void demo_cel_sledz(void)		// $6D4D  Track one wolf. Clear the five tracking bytes if the target leaves the window.
{
	u8 a = bajt_czytaj(MEM16(A_scena_cel_atrybuty));
	if (a == 0)
	{
		a = bajt_czytaj(MEM16(A_demo_cel_sprajt_ptr));
		if (a >= 0x40 && a < 0xC0)
		{
			demo_cel_celuj(a);
			return;
		}
	}
	wypelnij_bajtami(0, 5, A_demo_cel_odleglosc_min);
}

void demo_autopilot_mamy(void)			// $6CAB  Replace the joystick in demo mode until the player takes a hit.
{
	if (tryb_gry != 0)
		return;
	if (mama_trafiona != 0)
		return;
	if (mama_schwytana_stan != 0)
	{
		mama_sterowanie = 0;
		return;
	}
	demo_unik_pocisku_krok();
	if (demo_unik_aktywny != 0)
		return;
	if (mieso_stan == 1)			// Move up to fetch the meat.
	{
		demo_sterowanie_gora();
		return;
	}
	if (demo_cel_sprajt_ptr != 0)		// Test only the low pointer byte at $6cd3.
	{
		demo_cel_sledz();
		return;
	}
	// Choose from the six active wolves within $40 through $bf. Their sprite coordinates start at
	// $8852.
	for (u8 k = 0; k < 6; k++)
	{
		if (f_aktywny[OB_WILKI + k] == 0)
			continue;
		u8 sy = MEM(0x8852 + 4 * k);
		if (sy < 0x40 || sy >= 0xC0)
			continue;
		u8 r = sy - MEM(0x8842);
		if (sy < MEM(0x8842))
			r = (u8)~r;		// Complementing a negative difference gives its magnitude minus one ($6d25).
		u8 minimum = demo_cel_odleglosc_min;
		if (minimum != 0)
		{
			if (minimum >= r)	// Accept a strictly larger value.
				continue;
			minimum = r;
		}
		demo_cel_odleglosc_min = minimum;
		ZAPISZ16(A_demo_cel_sprajt_ptr, 0x8852 + 4 * k);
		ZAPISZ16(A_scena_cel_atrybuty, ob_adr_lo[OB_WILKI + k] + (ob_adr_hi[OB_WILKI + k] << 8) + 1);
	}
	if (demo_cel_sprajt_ptr == 0)
		return;
	u8 c = MEM(0x8842);
	if (bajt_czytaj(MEM16(A_demo_cel_sprajt_ptr)) >= c)
		demo_sterowanie_dol();
	else
		demo_sterowanie_gora();
	return;
}
