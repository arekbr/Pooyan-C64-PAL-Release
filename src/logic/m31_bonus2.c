// Second bonus game. Seven states at $6da6 handle the throws and the PERFECT award.
// ROM $6DA6-$71B8
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])
#define SEKW_LO		MEM(0x8F4A)		// Sequence pointer to the current wolf slot.
#define SEKW_HI		MEM(0x8F4B)
#define SEKW()		((u16)SEKW_LO | ((u16)SEKW_HI << 8))
#define SEKW_USTAW(w)	{ SEKW_LO = (u8)(w); SEKW_HI = (u8)((w) >> 8); }
#define ODLICZANIE	atrakcja_suma_ptr	// $8F48  Tick countdown before the throw or pause.
#define MIGOTANIE	MEM(0x8F54)		// Bit 0 flashes PERFECT.

static u8 daa_podwojenie(u8 a)		// Double the packed decimal value and apply DAA.
{
	u16 s = (u16)a + a;
	u8 r = (u8)s;
	u8 corr = 0;
	if ((a & 0x0F) + (a & 0x0F) > 0x0F || (r & 0x0F) > 9)
		corr = 0x06;
	if (s > 0xFF || r > 0x99)
		corr |= 0x60;
	return (u8)(r + corr);
}

// State 0
static void bonus2_stan0_start(void)	// $6DB8
{
	zagraj_utwor_16();
	u8 a = numer_rundy >> 2;
	if (a >= 7)
		a = 7;
	u16 de = SLOWOK(70F3, (u8)(a << 1));	// Select the sequence for this stage.
	SEKW_USTAW(de);
	ODLICZANIE = 0x40;			// Initial delay.
	bonus2_stan++;
}

// State 1
static void bonus2_wilk_wystrzel(void)	// $6EC9  The throwing wolf enters state 6 and launches a projectile.
{
	X(stan) = 6;
	obiekt_ustaw_animacje(T_anim_wilk_pozycja_a);
	wilk_wystrzel_pocisk();
	bonus2_licznik_rzutow++;
}

static void bonus2_wilk_rzuca(void)	// $6E86
{
	if (ODLICZANIE)
	{
		ODLICZANIE--;
		return;
	}
	ODLICZANIE = (bonus2_licznik_rzutow & 2) ? 0x2C : 0x20;
	u16 hl = SEKW();
	u8 n = R(hl);
	if (n == 0xFF)
		return;
	for (u8 i = OB_POCISKI; i < OB_POCISKI + 3; i++)
	{
		if (!f_stan[i])			// Search for a free shot.
		{
			// A full pool leaves this wolf next in line.
			SEKW_USTAW(hl + 1);
			xi = 3 + n;
			bonus2_wilk_wystrzel();
			return;
		}
	}
}

static void bonus2_wilk_obiekt_krok(void)	// $6F2D
{
	u8 a = X(stan);
	if (a == 2)
	{
		obiekt_st02_zanik();
		return;
	}
	if (a < 0x0B)
	{
		obiekt_krok_animacji();
		return;
	}
	a -= 0x0B;
	if (a == 0)
		obiekt_st11_lot_start();
	else if (a == 1)
		obiekt_st12_lot();
	// Only two states in this table.
}

static void bonus2_wilki_aktualizuj(void)	// $6EDB
{
	xi = OB_WILKI;
	for (u8 b = 14; b; b--)
	{
		bonus2_wilk_obiekt_krok();
		xi++;
	}
	if (R(SEKW()) != 0xFF)
		return;
	for (u8 i = OB_POCISKI; i < OB_POCISKI + 3; i++)
		if (f_stan[i])
			return;
	bonus2_stan++;
	kolejka_wstaw(0x06, 0x35);		// Flash BONUS STAGE.
	u8 e = 0x08;				// Text $08 for a partial score.
	if ((u8)(bonus2_liczba_wilkow * 3) == licznik_trafien_bonusu)
	{
		bonus2_stan = 4;
		e = 0x10;			// Text $10 for a full score.
	}
	ODLICZANIE = 0x40;
	kolejka_wstaw(0x06, e);
	ob_zeruj(OB_STRZALY, 2);		// Two player shots at $8c90.
}

static void bonus2_stan1_gra(void)	// $6E59
{
	bonus_mrugaj_napis();
	bonus2_wilk_rzuca();			// Update the bonus wolves ($6e75).
	bonus2_wilki_aktualizuj();
	odczyt_wejscia_gracza();
	mama_krok_klatki();
	obiekty_do_sprajtow();
	zycie_za_punkty();
	test_koniec_fazy();
	strzaly_vs_cele();
	dzwiek_kolejka_wyslij();
}

// States 2 through 6
static void bonus2_stan2_wynik(void)	// $6F42
{
	bonus2_stan++;
	u8 a = licznik_trafien_bonusu;
	if (a)
		a = binarne_na_bcd(a);
	u16 hl = rysuj_dwie_cyfry_bcd(a, 0x8634);	// Display the hit count at video RAM + $234.
	hl += wy_bc;
	hl += wy_bc;
	rysuj_dwie_cyfry_bcd(daa_podwojenie(wy_e), hl);	// Show twice the count two cells higher.
}

static void bonus2_stan3_odliczanie_trafien(void)	// $6F5E
{
	if (ODLICZANIE == 0x20)
	{
		if (licznik_trafien_bonusu)
		{
			kolejka_wstaw(0x03, 0x15);	// Add 200 points per tick.
			if (--licznik_trafien_bonusu)
				return;
		}
	}
	if (--ODLICZANIE)
		return;
	ODLICZANIE = 0x60;
	bonus2_stan = 6;
}

static void bonus2_stan4_perfect(void)	// $6F9D
{
	u8 b = bonus2_liczba_wilkow;
	MEM(0x8634) = b;
	bonus2_liczba_wilkow = (u8)(b * 5);
	MEM(0x8614) = 0;			// Erase three cells at stride -$20.
	MEM(0x85F4) = 0;
	MEM(0x85D4) = 0;
	bonus2_stan++;
	ODLICZANIE = 0x80;
	zagraj_efekt_13();
	kolejka_wstaw(0x06, 0x27);		// Text $27, PERFECT.
}

static void bonus2_stan5_perfect_odliczanie(void)	// $7032
{
	if (bonus2_liczba_wilkow)
	{
		bonus2_liczba_wilkow--;
		kolejka_wstaw(0x03, 0x15);	// Award 200 points.
	}
	if (!ODLICZANIE)
	{
		ODLICZANIE = 0x20;
		bonus2_stan++;
		return;
	}
	ODLICZANIE--;
	if (ODLICZANIE & 0x0F)
		return;
	MIGOTANIE++;
	kolejka_wstaw(0x06, (MIGOTANIE & 1) ? 0x27 : 0xA7);	// Bit 7 erases PERFECT.
}

static void bonus2_stan6_koniec(void)	// $705F
{
	if (--ODLICZANIE)
		return;
	dzwiek_wycisz_wszystko();
	licznik_trafien_bonusu = 0;
	podstan_gry = 6;			// End the round.
}

void bonus2_automat(void)		// $6DA6  Substate 15 selects this bonus when round bit 1 is set.
{
	switch (bonus2_stan)
	{
	case 0:
		bonus2_stan0_start();
		break;
	case 1:
		bonus2_stan1_gra();
		break;
	case 2:
		bonus2_stan2_wynik();
		break;
	case 3:
		bonus2_stan3_odliczanie_trafien();
		break;
	case 4:
		bonus2_stan4_perfect();
		break;
	case 5:
		bonus2_stan5_perfect_odliczanie();
		break;
	case 6:
		bonus2_stan6_koniec();
		break;
	default:				// Only seven states in the table.
		break;
	}
}
