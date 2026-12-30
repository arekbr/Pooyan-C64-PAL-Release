// Wolves on the cliff and the falling rocks ($2e3d).
// ROM $2E36-$308A
#include "pamiec.h"
#include "procedury.h"

#define SKL(i)		TABR(0x8F00, i)		// Slots and timers occupy page $8f.

static u8 sl_ix;		// Low byte of IX at $8f1c + n.
static u8 sl_n;			// IXL & 3.
static u8 sl_adr;		// Low byte of the timer address at $8f28 + 2*n.

static u8 licznik_slotu(void)		// $2E45  Return Z when the timer expires.
{
	sl_adr = 0x28 + 2 * sl_n;
	return --SKL(sl_adr) == 0;
}

static void rysuj_klatke(u16 de)	// $2E52  Select the tile address and draw a 2 by 2 block at $3325.
{
	kafle_rysuj_2x2(de, 0x8400 | TABN(skala_pozycje_wilkow, sl_n));
}

static u8 numer_rundy_max16(void)
{
	u8 a = numer_rundy;
	return a < 0x10 ? a : 0x10;
}

// State 1 ($2e5e). Every fourth tick, count down towards the next free rock.
static void stan1_kamien(void)
{
	u8 b = 3, o = OB_RZUCANE;
	if (licznik_klatek2 & 3)
		return;
	if (!licznik_slotu())
		return;
	SKL(sl_adr) = 1;
	while ((f_aktywny[o] | f_zawieszony[o]) & 1)	// A slot is free when both low bits are clear.
	{
		o++;
		if (!--b)
			return;
	}
	SKL(sl_adr) = (u8)(0x27 - numer_rundy_max16());	// Complement of min(round, 16) minus $28.
	SKL(sl_adr + 1) = (u8)(o - OB_RZUCANE);		// Rock number = ~B & 3.
	f_aktywny[o] = 7;				// Type 7 is a rock.
	f_stan[o] = 0x10;
	f_a[o] = TABN(skala_pas_kamienia, sl_n);
	f_b_ul[o] = 0x40;
	f_b[o] = 0x1A;
	f_kod[o] = 0x2E;
	f_atr[o] = 0x40;
	SKL(sl_ix)++;
	rysuj_klatke(0x2DFE);
	zagraj_efekt_0c();
}

// State 2 ($2ecb). Lift the rock.
static void stan2_podniesienie(void)
{
	u8 o;
	if (!licznik_slotu())
		return;
	SKL(sl_adr) = (u8)(2 * numer_rundy_max16() + 0x18);
	o = OB_RZUCANE + SKL(sl_adr + 1);
	f_kod[o]++;
	f_b_ul[o] = 0;
	f_b[o]--;
	SKL(sl_ix)++;
	rysuj_klatke(0x2E1E);
}

// $305F  A hit ends the caller's turn.
static u8 kolizja_z_mama(void)
{
	u8 b = TABN(skala_pasy_mamy, sl_n);
	u8 c = (u8)(mama_a - 7);
	if ((u8)(c + 0x0E) < b)			// Hit window from p-7 through p+6.
		return 0;
	if (c >= b)
		return 0;
	if (wilki_atak_stan | mama_schwytana_stan)
		return 0;
	mama_trafiona = 1;
	zagraj_efekt_0d();
	return 1;
}

// State 3 ($2f01). Test the falling rock against the basket.
static void stan3_zrzut(void)
{
	u8 o;
	if (kolizja_z_mama())
		return;
	if (!licznik_slotu())
		return;
	SKL(sl_adr) = 0x0C;
	o = OB_RZUCANE + SKL(sl_adr + 1);
	f_kod[o]--;
	f_b_ul[o] = 0xC0;
	f_b[o]++;
	SKL(sl_ix)++;
	rysuj_klatke(0x2DFE);
}

// State 4 ($2f2f). Select a delay at $2f93 by round, difficulty and wolf count.
static void stan4_koniec_cyklu(void)
{
	u8 a, b, e;
	u16 w;
	if (!licznik_slotu())
		return;
	if (!skala_wilki_pokazane)
		return;
	a = numer_rundy >> 2;
	if (a >= 4)
		a = 3;
	b = a;
	a = (u8)(((dip_trudnosc & 4) >> 1) + b);
	w = SLOWOK(2F93, (u8)(a << 1));
	a = skala_wilki_pokazane - 1;
	if (a >= 0x20)
		a = 0x1F;
	e = R(w + a);
	if (sl_adr != 0x28)			// Mix in bits from the previous timer.
		e += SKL(sl_adr - 2) & 0x1C;
	SKL(sl_adr) = e;
	ob_zeruj(OB_RZUCANE + SKL(sl_adr + 1), 1);
	SKL(sl_ix) = 1;
	rysuj_klatke(0x2E1A);
}

void skala_slot_krok(u16 ix)			// $2E36
{
	u8 s = SKL((u8)ix);
	if (!s)
		return;
	sl_ix = (u8)ix;
	sl_n = (u8)ix & 3;
	switch (s - 1)
	{
	case 0: stan1_kamien(); break;
	case 1: stan2_podniesienie(); break;
	case 2: stan3_zrzut(); break;
	case 3: stan4_koniec_cyklu(); break;
	}
}
