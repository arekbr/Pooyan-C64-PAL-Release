// First bonus game. Score hits with meat and collect the remaining time bonus.
// ROM $0FD5-$122B
#include "pamiec.h"
#include "procedury.h"

// Decimal digits
u16 rysuj_dwie_cyfry_bcd(u8 a, u16 hl)		// $1119  Tens go at HL and units at HL-$20. Blank a leading zero.
{
	u8 d = a >> 4;
	if (!d)
		d = 0x10;
	*ZAPIS(hl) = d;
	hl -= 0x20;
	*ZAPIS(hl) = a & 0x0F;
	wy_bc = 0xFFE0;
	wy_e = a;
	return hl;
}

u8 binarne_na_bcd(u8 b)		// $1131  Two BCD digits in A and hundreds in C. B=0 means 256 increments.
{
	u8 a = 0, c = 0;
	do
	{
		a++;
		if ((a & 0x0F) == 0x0A)
			a += 6;
		if (a >= 0xA0)
		{
			a += 0x60;
			c++;
		}
	} while (--b);
	wy_c = c;
	return a;
}

// Release wolves
static u8 wilk_utworz(u8 e)		// $119A  Return 1 after filling a slot so the caller ends the search.
{
	if ((f_aktywny[xi] | f_zawieszony[xi]) & 1)
		return 0;
	f_aktywny[xi] = 1;
	f_stan[xi] = 3;
	f_a[xi] = e;
	f_a_ul[xi] = 0;
	f_b_ul[xi] = 0;
	f_b[xi] = 0;
	f_flagi[xi] = 0;
	f_typ[xi] = 1;
	f_spec[xi] = 0;
	u8 a = (numer_rundy & 0x3F) >> 2;
	a = TABN(wilki_tab_predkosc, a);
	f_pred_plus[xi] = a;
	f_pred_minus[xi] = (u8)(0 - a);
	obiekt_ustaw_animacje(T_anim_wilk_bieg_a);
	a = (numer_rundy & 0x3F) >> 2;
	opoznienie_wypuszczania = TABN(wilki_tab_odstep, a);
	ram_8F5F++;
	wilki_zywe++;
	return 1;
}

void wilki_wypuszczanie(void)		// $1171  Run only while the bonus flag is set.
{
	if (opoznienie_wypuszczania)
	{
		opoznienie_wypuszczania--;
		return;
	}
	if (wilki_pozostale <= wilki_zywe)	// Stop on equality or borrow.
		return;
	if (wilki_zywe >= 6)
		return;
	xi = OB_WILKI;
	for (u8 b = 6; b; b--)
	{
		if (wilk_utworz(0x1D))
			return;
		xi++;
	}
}

static void wilki_aktualizuj_wszystkie(void)	// $1219  Update the fourteen slots starting at $8ae0.
{
	xi = OB_WILKI;
	for (u8 b = 14; b; b--)
	{
		wilk_automat();
		xi++;
	}
}

// Bonus state machine
static void bonus1_ramka_po_stanie(void)	// $1035  States 2 through 5 return via $0fde.
{
	pociski_aktualizuj_wszystkie();
	wilki_aktualizuj_wszystkie();
	obiekty4_petla();
	obiekty_do_sprajtow();
}

static void odczyt_wejscia_bonus(void)	// $1042  Store the controls in field 7. Enable Fire only when object 1 has a nonzero coordinate.
{
	mieso_wlaczone = 1;
	xi = 0;
	yi = OB_STRZALY;
	if (f_stan[0] || (mama_schwytana_stan | ram_8F57))
	{
		f_typ[0] = 0;
		return;
	}
	u8 a = odwroc_ekran_flaga ? sprzet_wejscie(1) : sprzet_wejscie(2);
	f_typ[0] = (u8)~a;
	if (!f_b[1])			// IX + 30 is field 6 of the next record.
		f_typ[0] &= (u8)~0x10;
}

static void bonus1_test_koniec_wilkow(void)	// $107D
{
	if (wilki_pozostale)
		return;
	bonus1_stan++;
	kolejka_wstaw(0x06, 0x35);		// BONUS STAGE
	bonus1_licznik_czasu = 0x40;
}

static void bonus1_stan0_start(void)	// $0FEF
{
	wilki_pozostale = 0x0F;
	bonus_stage_flaga = 1;
	mieso_wlaczone = 1;
	bonus1_stan = 1;
	zagraj_utwor_16();
}

static void bonus1_stan1_walka(void)	// $1016
{
	bonus_mrugaj_napis();
	odczyt_wejscia_bonus();
	bonus1_test_koniec_wilkow();
	u8 c = mama_krok_klatki();
	przeciwnicy_krok(c);
	wilki_aktualizuj_wszystkie();
	obiekty4_petla();
	obiekty_do_sprajtow();
	kolizje_krok();
	dzwiek_kolejka_wyslij();
}

static void bonus1_stan2_pauza(void)	// $1090
{
	if (bonus1_licznik_czasu)
	{
		bonus1_licznik_czasu--;
		return;
	}
	bonus1_stan++;
	kolejka_wstaw(0x06, 0x34);		// BONUS POINT MEAT / WOLF
}

static void bonus1_stan3_podsumowanie(void)	// $10A2
{
	u8 a = bonus1_licznik_a;
	if (a >= 0x0A)
		a = binarne_na_bcd(a);
	rysuj_dwie_cyfry_bcd(a, 0x8650);		// Video RAM + $250.
	a = bonus1_licznik_a;
	if (a && a < 0x0C)			// Award 200 points per unused piece for one through eleven pickups.
	{
		u8 b = 12 - a;			// The count crosses seven in both directions. The result is always 12 minus the count.
		bonus1_licznik_czasu = b;
		b <<= 1;
		a = binarne_na_bcd(b);
		rysuj_dwie_cyfry_bcd(a, 0x85D0);	// Video RAM + $1d0.
	}
	a = bonus1_licznik_wilkow;
	if (a >= 0x0A)
		a = binarne_na_bcd(a);
	rysuj_dwie_cyfry_bcd(a, 0x8652);		// Video RAM + $252.
	a = bonus1_punkty_wilkow;
	if (a)
	{
		bonus1_licznik_czasu += a;
		u8 b = (u8)(a << 1);
		u8 e = binarne_na_bcd(b);
		if (wy_c)
			MEM(0x85F2) = wy_c;		// Hundreds digit at video RAM + $1f2.
		rysuj_dwie_cyfry_bcd(e, 0x85D2);	// Video RAM + $1d2.
	}
	bonus1_stan++;
	zagraj_efekt_13();
}

static void bonus1_stan4_naliczanie(void)	// $113C  Add 200 points per tick until time runs out.
{
	if (bonus1_licznik_czasu)
	{
		bonus1_licznik_czasu--;
		kolejka_wstaw(0x03, 0x15);		// Award $15 in the points table.
		return;
	}
	bonus1_licznik_czasu = 0x80;
	bonus1_stan++;
}

static void bonus1_stan5_koniec(void)	// $114F
{
	if (bonus1_licznik_czasu)
	{
		bonus1_licznik_czasu--;
		return;
	}
	wypelnij_bajtami(0, 9, A_demo_autopilot_pozycja_a);		// $8F5B-$8F63
	dzwiek_wycisz_wszystko();
	podstan_gry = 6;			// End the round after the bonus.
}

void bonus1_automat(void)		// $0FD5  Substate 15 selects this bonus when round bit 1 is clear.
{
	u8 s = bonus1_stan & 7;
	switch (s)
	{
	case 0:
		bonus1_stan0_start();
		return;
	case 1:
		bonus1_stan1_walka();
		return;
	case 2:
		bonus1_stan2_pauza();
		break;
	case 3:
		bonus1_stan3_podsumowanie();
		break;
	case 4:
		bonus1_stan4_naliczanie();
		break;
	case 5:
		bonus1_stan5_koniec();
		break;
	default:				// States 6 and 7 have no entry.
		return;
	}
	bonus1_ramka_po_stanie();
}
