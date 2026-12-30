// Meat pickup and throw. The five-way jump table starts at $277e.
// ROM $2778-$28C5
#include "pamiec.h"
#include "procedury.h"

#define IKONA_PELNA	0x2D51
#define IKONA_SZCZATEK	0x2D55
#define IKONA_ADR	0x84A7		// Video RAM + $0a7.

static void mieso_pokaz_ikone(void)	// $27B2  Wait for the basket to move down and for both projectile slots to release the meat.
{
	if (ram_8AB4 < 0x3C)
		return;
	if (obiekty_pociski_gracza & 2)
		return;
	if (ram_8CA8 & 2)
		return;
	mieso_stan++;
	przerywnik_zwloka_marszu = 8;
	if (tryb_gry == 0 && (faza_bonusu | mieso_wlaczone))
		MEM(0x8508) = 0x6F;		// Tile $6f at video RAM + $108 during the demo.
	if (ram_8D7A)
		mieso_wyzwolone = ram_8D7A;
	kafle_rysuj_2x2(IKONA_PELNA, IKONA_ADR);
}

static void mieso_stan0_oczekiwanie(void)	// $278F
{
	if (!mieso_wlaczone)
	{
		u8 wlacz = 0;
		if (wilk_grupa_aktywna && !mieso_wyzwolone)
		{
			mieso_wyzwolone++;
			wlacz = 1;
		}
		if (!wlacz)			// $27A5  Check for a nonzero multiple of eight wolves left.
		{
			if (wilki_pozostale == 0 || (wilki_pozostale & 7))
				return;
		}
		mieso_wlaczone = 1;
	}
	mieso_pokaz_ikone();
}

static void mieso_stan1_ikona(void)	// $27F3
{
	if (ram_8AB4 >= 0x34)			// Flash the icon every sixteen ticks.
	{
		przerywnik_zwloka_marszu--;
		if (przerywnik_zwloka_marszu)
			return;
		przerywnik_zwloka_marszu = 0x10;
		przerywnik_wilk_odliczanie++;	// Bit 0 selects the icon.
		kafle_rysuj_2x2((przerywnik_wilk_odliczanie & 1) ? IKONA_PELNA : IKONA_SZCZATEK, IKONA_ADR);
		return;
	}
	for (u8 s = OB_STRZALY; s < OB_STRZALY + 2; s++)	// $2813  Take the first free projectile slot.
	{
		if (f_aktywny[s])
			continue;
		mieso_stan = 2;			// $2823  Value 2 reserves the slot until the throw.
		f_aktywny[s] = 2;
		zagraj_efekt_0a();
		kafle_rysuj_2x2(IKONA_SZCZATEK, IKONA_ADR);
		if (faza_bonusu | mieso_wlaczone)
			MEM(0x8508) = 0x10;
		mama_trzymane_mieso = 1;
		ram_8A9E = (u8)(ram_8A86 + 0x0C);
		ram_8AA7 = 0x10;
		return;
	}
}

static void mieso_stan2_obiekt(void)	// $2856
{
	if (faza_bonusu == 0)
	{
		u8 n = 6;
		xi = 21;
		while (n && (f_aktywny[xi] | f_zawieszony[xi]))	// Search six slots backwards from $8c78. Both status bytes must be zero.
		{
			xi--;
			n--;
		}
		if (n == 0)
			return;			// Wait for a free object.
		f_zawieszony[xi] = 5;		// Type 5 displays 200 points.
		f_stan[xi] = 0x10;
		f_a_ul[xi] = 0;
		f_a[xi] = 8;
		f_b_ul[xi] = 0;
		f_b[xi] = 0x1A;
		f_kod[xi] = 0x37;
		f_atr[xi] = 0x42;
		MEM(0x8F32) = ob_adr_lo[xi];
		MEM(0x8F33) = ob_adr_hi[xi];
	}
	mieso_stan++;
	if (bonus_stage_flaga)
	{
		bonus1_licznik_a++;
		return;
	}
	mieso_odliczanie = 0x20;
	kolejka_wstaw(0x03, 0x15);		// Award $15 in the points table.
}

static void mieso_stan3_odliczanie(void)	// $28AD
{
	if (mieso_odliczanie)
	{
		mieso_odliczanie--;
		return;
	}
	mieso_stan++;
	if (faza_bonusu)
		return;
	wypelnij_bajtami(0, 0x18, MEM16(0x8F32));	// Release the points popup.
}

void mieso_automat(void)		// $2778  Dispatch from the low three bits once per projectile update.
{
	switch (mieso_stan & 7)
	{
	case 0:
		mieso_stan0_oczekiwanie();
		break;
	case 1:
		mieso_stan1_ikona();
		break;
	case 2:
		mieso_stan2_obiekt();
		break;
	case 3:
		mieso_stan3_odliczanie();
		break;
	}					// State 4 returns immediately at $28c5.
}
