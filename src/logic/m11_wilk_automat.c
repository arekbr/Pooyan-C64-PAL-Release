// Wolves and balloons in the first bonus game.
// ROM $122C-$1582
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])
#define Y(f)		(f_##f[yi])

static u8 rB;				// Carry the low byte of the updated B coordinate between states.

static void wilk_stan10_koniec(void)	// $154D
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	obiekt_zwolnij();
}

static void wilk_stan9_punkty(void)	// $1518
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	u8 b = (u8)(bonus1_punkty_wilkow << 1);
	if (b)
	{
		u8 e = binarne_na_bcd(b);
		if (wy_c)
			MEM(0x85E9) = wy_c;		// Video RAM + $1e9.
		rysuj_dwie_cyfry_bcd(e, 0x85C9);	// Video RAM + $1c9.
	}
	u8 a = X(z22);
	if (a == 7)
	{
		wilk_zaczyna_upadek();
		return;
	}
	X(z19) = a + 1;
	X(licznik) = 1;
	X(stan)++;
	wilk_stan10_koniec();			// Continue into state 10 on the same tick.
}

static void wilk_stan8_trafiony(void)	// $14DC
{
	u8 b = 1, c = X(z23);
	u8 l = lancuch_trafien;
	if (l)
	{
		c = X(z18) + 1;
		if (c)
		{
			if (l >= 5)
				l = 4;
			b = l - 1;
			c = b;
			if (b)
			{
				l = 1;
				do
					l <<= 1;
				while (--b);
			}
			bonus1_punkty_wilkow += l;
			bonus1_licznik_wilkow++;
			b = 0x38;
		}
	}
	X(licznik) = b;
	obiekt_ustaw_animacje(SLOWOK(1557, (u8)(c << 1)));
	X(stan)++;
	wilk_stan9_punkty();
}

static void wilk_stan5_ruch_poziomy(void)	// $1496
{
	obiekt_krok_animacji();
	u8 b = (u8)(0 - X(pred_minus));
	u8 a = X(a_ul);
	if (a < b)
		X(a)--;
	X(a_ul) = (u8)(a + X(pred_minus));
	b = X(a);
	if (X(typ))
	{
		if (b < 4)
		{
			X(stan) = 0;
			X(licznik) = 0x20;
		}
		return;
	}
	if (b >= 2)
		return;
	obiekt_ustaw_animacje(T_anim_wybuch_i_kula);
	X(stan) = 2;
	X(licznik) = 0x28;
}

static void wilk_zakoncz_powrot(void)	// $141C
{
	if (X(b) >= 2)
		return;
	X(flagi) = 0;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_a);
}

static void wilk_utworz_drugi_obiekt(u8 c)	// $142C  Balloon yi belongs to wolf xi.
{
	Y(aktywny) = 1;
	Y(stan) = 4;
	Y(z20) = c;
	Y(typ) = 0;
	Y(anim_licz) = 0;
	Y(b_ul) = (u8)(X(b_ul) + 0x80);
	Y(a_ul) = (u8)(X(a_ul) + 0x80);
	Y(a) = (u8)(X(a) - 1);
	Y(b) = (u8)(X(b) + 1);
	u8 a = poziom_trudnosci;
	if (a >= 8)
		a = 7;
	a = TABN(obiekt_tab_predkosci, a);
	if (numer_rundy & 1)
		a = (u8)(0 - a);
	Y(pred_minus) = a;
	X(pred_minus) = a;
	Y(spec) = a;
	Y(anim_lo) = (u8)T_anim_balony_nadmuch;
	Y(anim_hi) = (u8)(T_anim_balony_nadmuch >> 8);
	Y(licznik) = 0x28;
	zagraj_efekt_04_warunkowo();
}

static void wilk_przejscie_stan4(void)	// $13DB
{
	licznik_wielozadaniowy++;
	if (!licznik_wielozadaniowy)
		licznik_wielozadaniowy++;
	u8 c = licznik_wielozadaniowy;
	X(z20) = c;
	X(anim_lo) = (u8)T_anim_wilk_chwyt_a;
	X(anim_hi) = (u8)(T_anim_wilk_chwyt_a >> 8);
	X(anim_licz) = 0;
	X(licznik) = 0x28;
	X(stan) = 4;
	wilk_utworz_drugi_obiekt(c);
}

static void wilk_szukaj_wolnego_slotu(void)	// $13BC  Find a free balloon among the five at $8b70.
{
	yi = OB_BALONY;
	for (u8 b = 5; b; b--)
	{
		if (!((Y(aktywny) | Y(zawieszony)) & 1))
		{
			wilk_przejscie_stan4();
			return;
		}
		yi++;
	}
}

static void wilk_wybierz_cel(void)	// $12D0
{
	u8 a = (numer_rundy & 0x1F) >> 2;
	u16 de = SLOWOK(12FB, (u8)(a << 1));
	a = licznik_wielozadaniowy & 0x0F;
	u8 c = R(de + a);
	a = X(b);
	if (a == c)
	{
		if (rB >= 0x20)			// Approach at $1383.
			return;
		wilk_szukaj_wolnego_slotu();
		return;
	}
	if (a < 0x14)
		return;
	X(flagi) = 1;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_b);
}

static void wilk_lot_koncowka(void)	// $1399  Fewer than three wolves left.
{
	u8 a = X(b);
	if (a < 0x07)
	{
		if (!(X(flagi) & 1))
			return;
		wilk_zakoncz_powrot();
		return;
	}
	if (a >= 0x14)
	{
		if (X(flagi) & 1)
			return;
		wilk_wybierz_cel();
		return;
	}
	if (opoznienie_startu_wilka)
	{
		opoznienie_startu_wilka--;
		return;
	}
	if (rB >= 0x80)
		return;
	opoznienie_startu_wilka = TABN(wilk_tab_opoznien, numer_rundy & 0x07);
	wilk_szukaj_wolnego_slotu();
}

static void wilk_stan3_lot(void)	// $12AF
{
	obiekt_krok_animacji();
	if (X(flagi))			// $13FE  Decreasing coordinate.
	{
		u8 b = (u8)(0 - X(pred_minus));
		u8 a = X(b_ul);
		if (a < b)
			X(b)--;
		a = (u8)(a + X(pred_minus));
		X(b_ul) = a;
		rB = a;
		if (wilki_pozostale < 3)
		{
			wilk_lot_koncowka();
			return;
		}
		wilk_zakoncz_powrot();
		return;
	}
	u8 a = (u8)(X(b_ul) + X(pred_plus));
	if (a < X(b_ul))		// Carry.
		X(b)++;
	X(b_ul) = a;
	rB = a;
	if (wilki_pozostale < 3)
	{
		wilk_lot_koncowka();
		return;
	}
	wilk_wybierz_cel();
}

static void wilk_stan1_powrot(void)	// $1270
{
	obiekt_krok_animacji();
	u8 b = (u8)(0 - X(pred_minus));
	u8 a = X(b_ul);
	if (a < b)
		X(b)--;
	X(b_ul) = (u8)(a + X(pred_minus));
	if (X(b))
		return;
	obiekt_zwolnij();
	wilki_zywe--;
	u8 c = wilki_pozostale;
	if (c)
		wilki_pozostale--;
	if (podstan_gry == 4)
		wilki_na_klifie++;
	a = c - 1;
	if (a >= 0x0A)
		return;
	MEM(0x8743) = a;			// Wolf count at video RAM + $343.
}

static void wilk_stan0_czekanie(void)	// $125F
{
	if (--X(licznik))
		return;
	X(stan)++;
	X(flagi) = 1;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_b);
}

void wilk_automat(void)		// $122C
{
	if (!((X(aktywny) | X(zawieszony)) & 1))
		return;
	u8 s = X(stan) & 0x1F;
	switch (s)
	{
	case 0:
		wilk_stan0_czekanie();
		break;
	case 1:
		wilk_stan1_powrot();
		break;
	case 2:
		obiekt_st02_zanik();
		break;
	case 3:
		wilk_stan3_lot();
		break;
	case 4:
		wilk_st04_zlap_balon();
		break;
	case 5:
		wilk_stan5_ruch_poziomy();
		break;
	case 6:
		wilk_st06_bieg_po_ziemi();
		break;
	case 7:
		wilk_st07_porywa_prosiaka();
		break;
	case 8:
		wilk_stan8_trafiony();
		break;
	case 9:
		wilk_stan9_punkty();
		break;
	case 10:
		wilk_stan10_koniec();
		break;
	case 11:
		obiekt_st11_lot_start();
		break;
	case 12:
		obiekt_st12_lot();
		break;
	case 13:
		wilk_st13_spadanie_start();
		break;
	case 14:
		wilk_st14_spadanie_pauza();
		break;
	case 15:
		wilk_st15_spadanie();
		break;
	case 16:
		obiekt_st16_suma_rom();
		break;
	default:				// Ignore states above $10 ($1239).
		break;
	}
}
