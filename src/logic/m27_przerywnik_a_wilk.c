// Forest intermission. Wolves catch the piglets and carry them away.
// ROM $66F1-$6821
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])
#define Y(f)		(f_##f[yi])

static void wilk_koniec_biegu(void)	// $6792  Start the carrying animation with speed $18.
{
	X(stan)++;
	X(pred_plus) = 0x18;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_b);
}

static void wilk_chwyt(void)		// $675E  Wolf xi catches piglet yi.
{
	liczba_swinek_zabranych++;
	Y(zawieszony) = 2;
	u8 a = X(a_ul);
	if (a < 0x80)
		Y(a)--;
	Y(a_ul) = (u8)(a - 0x80);
	a = (u8)(X(b_ul) + 0x40);
	if (a < 0x40)
		Y(b)--;
	Y(b_ul) = a;
	Y(kod) = 0xC0;
	X(typ) = ob_adr_lo[yi];			// Store the captured object's address in fields 7 and 8.
	X(flagi) = ob_adr_hi[yi];
	przerywnik_odliczanie_a = 0x20;
	wilk_koniec_biegu();
}

static void wilk_czekaj(void)		// $66FD  State 0
{
	if (!przerywnik_wilki_zezwolenie)
		return;
	if (przerywnik_wilk_odliczanie)
	{
		przerywnik_wilk_odliczanie--;
		return;
	}
	przerywnik_wilk_odliczanie = 0x12;
	X(stan)++;
	X(a_ul) = 0;
	X(b_ul) = 0;
	X(a) = 0x15;
	X(b) = 2;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_a);
	X(pred_plus) = 0x2C;
}

static void wilk_bieg(void)		// $672A  State 1
{
	obiekt_krok_animacji();
	u8 a = (u8)(X(b_ul) + X(pred_plus));
	if (a < X(b_ul))
		X(b)++;
	X(b_ul) = a;
	if (X(b) >= 0x18)
	{
		wilk_koniec_biegu();
		return;
	}
	yi = OB_RZUCANE;
	for (u8 b = 3; b; b--)
	{
		if (!Y(zawieszony) && X(b) == Y(b))
		{
			wilk_chwyt();
			return;
		}
		yi++;
	}
}

static void wilk_unosi(void)		// $67A0  State 2
{
	if (przerywnik_odliczanie_a)
	{
		przerywnik_odliczanie_a--;
		return;
	}
	obiekt_krok_animacji();
	if (X(flagi))				// High byte of the piglet's address.
	{
		yi = OB_Z_LO(X(typ));
		u8 a = Y(b_ul);
		if (a < X(pred_plus))
			Y(b)--;
		Y(b_ul) = (u8)(a - X(pred_plus));
	}
	u8 a = X(b_ul);
	if (a < X(pred_plus))
		X(b)--;
	X(b_ul) = (u8)(a - X(pred_plus));
	if (X(b))
		return;
	X(stan)++;
}

void przerywnik_koniec(void)		// $67DF  Return to substate 1 and clear objects and scenery.
{
	przerywnik_zrobiony = 1;
	licznik_podstanu = 1;
	podstan_gry = 1;
	wypelnij_bajtami(0, 9, A_wilki_atak_licznik);	// $8928-$8930
	ob_zeruj(0, NOB);			// $8A80-$8CBF
	MEM(0x8CC0) = 0;			// LDIR clears one extra byte beyond the object records.
	u16 hl = 0x8442;			// Clear 29 rows of 29 cells at video RAM + $042, skipping three cells per row.
	for (u8 c = 0x1D; c; c--)
	{
		hl = wypelnij_bajtami(0x10, 0x1D, hl);
		hl += 3;
	}
}

void przerywnik_a_wilk_automat(void)	// $66F1  Wait, run and catch, carry, then finish the intermission.
{
	switch (X(stan))
	{
	case 0:
		wilk_czekaj();
		break;
	case 1:
		wilk_bieg();
		break;
	case 2:
		wilk_unosi();
		break;
	case 3:
		przerywnik_koniec();
		break;
	default:				// Only four states are defined.
		break;
	}
}
