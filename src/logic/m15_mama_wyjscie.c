// End of the first phase. The basket comes down and the piglets march past.
// ROM $28C6-$2C3E
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])
#define WZOR_BA		0x2BE1		// Four $ba tiles.

// Using a variable here keeps Oscar64 from folding two indexed increments into an invalid INC
// absolute,Y. The load, add and store sequence works for both indices.
static u8 jedynka = 1;

static void mama_wyjscie_krok_animacji(void)	// Alternate sprite codes $15 and $1e every four ticks.
{
	X(spec) += jedynka;		// Keep the addition through jedynka.
	if (!(X(spec) & 3))
		X(kod) = (X(kod) != 0x15) ? 0x15 : 0x1E;
}

void mama_wyjscie_zjazd(void)		// State 0 ($2901). Pay out the rope and load the sprites at $2d59.
{
	X(licznik) = 1;
	X(a)++;
	if (X(a) >= 0xDC)			// Bottom of the rope.
	{
		mama_ustaw_cztery_sprajty(0x2D59);
		ram_8A91 = 0x0C;
		ram_8A82++;
		mama_a -= 3;
		ram_8A9C = 0;
		ram_8A9E = 0;
		zagraj_utwor_10_13();
		return;
	}
	mama_synchronizuj_czesci();
	if ((u8)MEM16(A_lina_wskaznik_kafla) == 0xF9)
		return;
	lina_wydluz_krok();
	kolowrotek_faza_wstecz();
}

void mama_wyjscie_bieg_lewo(void)	// State 1 ($29a0). Decrease B by two until the MAMA call.
{
	X(licznik) = 3;
	mama_wyjscie_krok_animacji();
	X(b) -= 2;
	if (X(b) >= 0x2C)
		return;
	pochod_odliczanie = 0x30;		// A comes from colour RAM + $343 plus $30.
	X(licznik) = 0x18;
	X(stan)++;
	kolejka_wstaw(0x06, 0x14);		// Text $14.
}

void mama_wyjscie_zawrot(void)		// State 2 ($2a01). Flip the sprite, use tile $bc and show the second call.
{
	X(licznik) = 8;
	X(atr) |= 0x80;
	MEM(0x875A) = 0xBC;
	MEM(0x875B) = 0xBC;
	MEM(0x875C) = 0xBC;
	X(stan)++;
	kolejka_wstaw(0x06, 0x15);		// Text $15.
	if (liczba_swinek_zabranych >= 9)
		liczba_swinek_zabranych = 8;
}

void mama_wyjscie_bieg_prawo(void)	// State 3 ($2a32). Add 1.5 to B per tick. Queue events at $52 and $64, then switch states at $ac.
{
	X(licznik) = 3;
	mama_wyjscie_krok_animacji();
	u8 n = (u8)(0x80 + X(b_ul));
	u8 c = (n < 0x80);			// Carry from the fractional byte.
	X(b_ul) = n;
	u8 b = (u8)(X(b) + c + 1);
	X(b) = b;
	if (b == 0x52)
	{
		kolejka_wstaw(0x06, 0x94);
		return;
	}
	if (b == 0x64)
	{
		kolejka_wstaw(0x06, 0x95);
		return;
	}
	if (b < 0xAC)
		return;
	X(stan)++;
}

void mama_wyjscie_kontrola_kodu_podstanu14(void)	// State 4 ($2a79). Wait $30 ticks and clear the flip bit.
{
	X(licznik) = 0x30;
	X(atr) &= 0x7F;
	X(stan)++;
}

void mama_wyjscie_kontrola_kodu_konca_przerywnika(void)	// State 5 ($2a96). Wait $18 ticks and set the flip bit.
{
	X(licznik) = 0x18;
	X(atr) |= 0x80;
	X(stan)++;
}

void mama_wyjscie_wybiegniecie(void)	// State 6 ($2ab3). At B >= $c0 move A by -3 and wait $40 ticks.
{
	X(licznik) = 2;
	mama_wyjscie_krok_animacji();
	X(b)++;
	if (X(b) < 0xC0)
		return;
	X(a) -= 3;
	X(stan)++;
	X(licznik) = 0x40;
}

void mama_wyjscie_koniec(void)		// State 7 ($2ae8). Clear the object records and cliff counters before substate 6.
{
	ob_zeruj(0, NOB);
	MEM(0x8CC0) = 0;			// LDIR also clears the byte at $8cc0.
	wilki_na_klifie = 0;
	liczba_swinek_zabranych = 0;
	skala_wilki_pokazane = 0;
	podstan_gry = 6;
}

static void mama_wyjscie_automat(void)	// $28DF  Wait for field 17, then index the jump table at $28f1.
{
	xi = OB_MAMA;
	X(licznik)--;
	if (X(licznik))
		return;
	switch (X(stan) & 7)
	{
	case 0:
		mama_wyjscie_zjazd();
		break;
	case 1:
		mama_wyjscie_bieg_lewo();
		break;
	case 2:
		mama_wyjscie_zawrot();
		break;
	case 3:
		mama_wyjscie_bieg_prawo();
		break;
	case 4:
		mama_wyjscie_kontrola_kodu_podstanu14();
		break;
	case 5:
		mama_wyjscie_kontrola_kodu_konca_przerywnika();
		break;
	case 6:
		mama_wyjscie_wybiegniecie();
		break;
	case 7:
		mama_wyjscie_koniec();
		break;
	}
}

u8 pochod_ikony_swinek(u8 a)		// $2BBF  Place $ba at video RAM + $37b and + $3bb. Return 1 to end the search.
{
	if (a != 1)
	{
		if (MEM(0x877B) == 0xBA)
			return 1;
		kafle_rysuj_2x2(WZOR_BA, 0x877B);
	}
	if (MEM(0x87BB) == 0xBA)
		return 0;
	kafle_rysuj_2x2(WZOR_BA, 0x87BB);
	return 0;
}

u8 pochod_tworz_obiekt(void)		// $2BE5  Return 1 once a new piglet occupies slot xi.
{
	if ((X(aktywny) | X(zawieszony)) & 1)
		return 0;
	X(aktywny) = 1;
	X(stan) = 0x11;
	X(a_ul) = 0;
	X(b_ul) = 0;
	X(a) = 0x1C;
	X(b) = 3;
	liczba_swinek_zabranych--;
	X(typ) = (liczba_swinek_zabranych & 1) ? 1 : 0;
	obiekt_ustaw_animacje(0x2D5D);
	u8 a = liczba_swinek_zabranych;
	if (a >= 0x0A)
		a = 0x0A;
	pochod_odliczanie = (u8)(0x20 - a);
	X(pred_plus) = 0x10;
	return 1;
}

void pochod_tworz_obiekty(void)		// $2B9A  Spawn at most one piglet per call. Search seventeen slots backwards from $8c60.
{
	if (liczba_swinek_zabranych < 2 && pochod_ikony_swinek(liczba_swinek_zabranych))
		return;
	if (pochod_odliczanie)
	{
		pochod_odliczanie--;
		return;
	}
	xi = 20;				// $8C60
	for (u8 b = 0x11; b; b--)
	{
		if (pochod_tworz_obiekt())
			return;
		xi--;
	}
}

void pochod_aktualizuj_obiekty(void)	// $2C2C  Update seventeen objects starting at $8ae0.
{
	xi = OB_WILKI;
	for (u8 b = 0x11; b; b--)
	{
		if (pochod_obiekt_krok())
			return;
		xi++;
	}
}

static void pochod_swinek_krok(void)		// $2B8D  Start the parade when the player reaches state 3.
{
	if (ram_8A82 < 3)
		return;
	pochod_tworz_obiekty();
	pochod_aktualizuj_obiekty();
}

void runda_koniec_krok(void)		// $28C6  Substate 5 begins when the last wolf is gone.
{
	pociski_krok_klatki();
	if (!(numer_rundy & 1))
	{
		podstan_gry = 6;
		return;
	}
	if (wilki_atak_stan)
	{
		podstan_gry = 4;
		return;
	}
	mama_wyjscie_automat();
	pochod_swinek_krok();
}
