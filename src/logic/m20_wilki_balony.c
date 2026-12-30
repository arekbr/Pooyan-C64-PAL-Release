// Seventeen states for wolves, balloons and projectiles. The dispatcher at $339b takes an object
// index in xi.
// ROM $338A-$40CF
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])
#define Y(f)		(f_##f[yi])
// Fields 20 and 21 hold the original address of a partner or parent.
#define ADRX_LO		(ob_adr_lo[xi])
#define ADRX_HI		(ob_adr_hi[xi])
#define ADRY_LO		(ob_adr_lo[yi])
#define ADRY_HI		(ob_adr_hi[yi])
#define y_z_adresu()	(yi = OB_Z_LO(X(z20)))		// Each of the 24 slots has a unique low address byte.
#define Y_OD(i)		(yi = (i))
#define Y_NAST()	(yi++)

// Local names for individual bytes of larger fields
#define fala_wspolrzedne_wsk_lo		MEM(0x8D6F)
#define fala_wspolrzedne_wsk_hi		MEM(0x8D70)
#define mama_a_sprajt			MEM(0x8842)	// Sprite buffer, slot 0, field 2.

#define USTAW_ANIM(adr)		{ X(anim_lo) = (u8)((adr) & 0xFF); X(anim_hi) = (u8)((adr) >> 8); X(anim_licz) = 0; }	// $381E
#define Y_WOLNY()		(!((Y(aktywny) | Y(zawieszony)) & 1))

static u8 rB;			// Updated fractional part of coordinate B.
static u8 rC;			// Wolf and balloon pair ID.
static u8 dzw;			// Sound command.
static u8 kol_d, kol_e;		// RST $38 event arguments.
static u16 wsk;			// DE after a word lookup.

// Animation and slot release
void obiekt_krok_animacji(void)		// $4006  Read attribute, sprite code and duration. A $ff byte introduces a jump address.
{
	if (X(anim_licz))
	{
		X(anim_licz)--;
		return;
	}
	u16 a = X(anim_lo) | ((u16)X(anim_hi) << 8);
	const u8 *p = ROMW(a);
	while (p[0] == 0xFF)
	{
		a = p[1] | ((u16)p[2] << 8);
		p = ROMW(a);
	}
	X(atr) = p[0];
	X(kod) = p[1];
	X(anim_licz) = p[2];
	a += 3;
	X(anim_lo) = (u8)a;
	X(anim_hi) = (u8)(a >> 8);
}

// The countdown alone handles most ticks.
#define ANIMACJA_KROK	if (X(anim_licz)) X(anim_licz)--; else obiekt_krok_animacji();

static void obiekt_iy_krok_animacji(void)	// $403C
{
	if (Y(anim_licz))
	{
		Y(anim_licz)--;
		return;
	}
	u16 a = Y(anim_lo) | ((u16)Y(anim_hi) << 8);
	const u8 *p = ROMW(a);
	while (p[0] == 0xFF)
	{
		a = p[1] | ((u16)p[2] << 8);
		p = ROMW(a);
	}
	Y(atr) = p[0];
	Y(kod) = p[1];
	Y(anim_licz) = p[2];
	a += 3;
	Y(anim_lo) = (u8)a;
	Y(anim_hi) = (u8)(a >> 8);
}

void obiekt_zwolnij(void)		// $3553  Clear fields 0 through 22. Leave field 23 intact.
{
	for (u8 p = 0; p < 23; p++)
		f_ob[p][xi] = 0;
}

// States 0 and 1. Run to the cliff
void licznik_wilkow_rysuj(void)		// $34C9  One or two BCD digits at video RAM + $343 and + $363.
{
	u8 a = wilki_pozostale, b = a;
	if (a >= 10)
	{
		if (faza_bonusu)
			return;
		a = 0;
		do				// Increment in decimal.
		{
			a++;
			if ((a & 0x0F) == 0x0A)
				a += 6;
			if (a >= 0xA0)
				a += 0x60;
		} while (--b);
		b = a;
	}
	MEM(0x8743) = a & 0x0F;
	a = b >> 4;
	if (a)
		MEM(0x8763) = a;
}

static void wilk_koniec_toru(void)		// $34B0
{
	obiekt_zwolnij();
	wilki_zywe--;
	if (wilki_pozostale)
		wilki_pozostale--;
	if (podstan_gry == 4)
		wilki_na_klifie++;
	licznik_wilkow_rysuj();
}

static void wilk_cel_ikona_stosu(void)		// $3473
{
	if (blokada_ikony_stosu)
	{
		X(zawieszony) = 1;
		return;
	}
	X(zawieszony) = 0;
	if (klif_ikony_licznik < 7)
	{
		klif_ikony_licznik++;
		wilk_wiersz_celu = TABK(3418, klif_ikony_licznik);
		MEM(0x86E3) = 0xD8;		// Wolf icon at video RAM + $2e3.
		MEM(0x86E4) = 0xD9;
		MEM(0x8703) = 0xDA;
		MEM(0x8704) = 0xDB;
		blokada_ikony_stosu = 1;
	}
	wilk_koniec_toru();
}

static void wilk_wybierz_kierunek_biegu(void)	// $33CA
{
	u8 cel = TABK(3418, klif_ikony_licznik & 0x0F);
	wilk_wiersz_celu = cel;
	if (cel == X(b))
	{
		u8 a = X(pred_plus);
		if (a < X(b_ul))
		{
			X(flagi) = a;		// The path from $33ec to $33e6 copies field 9 to field 8.
			USTAW_ANIM(0x3838);
			return;
		}
		wilk_cel_ikona_stosu();
		return;
	}
	if (cel >= X(b))
	{
		X(flagi) = 0;
		USTAW_ANIM(0x3829);
	}
	else
	{
		X(flagi) = 1;
		USTAW_ANIM(0x3838);
	}
}

static void wilk_st00_pauza_start(void)		// $33BD
{
	if (--X(licznik))
		return;
	X(stan)++;
	if (X(spec) & 1)			// $33F7  Last wolf of the round.
	{
		wilki_poziom_dodatkowy++;
		wilki_pozostale = 6;
		wilk_ostatni_flaga = 0;
		X(spec) = 0;
		wilk_wybierz_kierunek_biegu();
		if (X(flagi) & 1)
			USTAW_ANIM(0x3856)
		else
			USTAW_ANIM(0x3847)
		return;
	}
	wilk_wybierz_kierunek_biegu();
}

static void wilk_na_celu(u8 wiersz)		// $3464  At the target row ($3524).
{
	if (!wiersz)
	{
		wilk_koniec_toru();
		return;
	}
	if (podstan_gry != 4)
		return;
	if (X(pred_plus) < rB)
		return;
	wilk_cel_ikona_stosu();
}

void wilk_ruch_wstecz(void)		// $34F2
{
	u8 b = (u8)(0 - X(pred_minus)), a = X(b_ul);
	if (a < b)
		X(b)--;
	a += X(pred_minus);
	X(b_ul) = a;
	rB = a;
	u8 c = wilk_wiersz_celu;
	a = X(b) & 0x1F;
	if (a == c)
	{
		wilk_na_celu(a);
		return;
	}
	if (a >= c)
		return;
	if (!a)
	{
		wilk_koniec_toru();
		return;
	}
	if (podstan_gry != 4)
		return;
	X(flagi) = 0;
}

void wilk_ruch_w_przod(void)		// $343E  Advance B with carry into field 6 and compare against the target row.
{
	u8 a = X(b_ul) + X(pred_plus);
	if (a < X(pred_plus))
		X(b)++;
	X(b_ul) = a;
	rB = a;
	u8 c = wilk_wiersz_celu;
	a = X(b) & 0x1F;
	if (a < c)
		return;
	if (a == c)
	{
		wilk_na_celu(a);
		return;
	}
	X(flagi) = 1;
	USTAW_ANIM(0x3838);
}

static void wilk_st01_bieg(void)		// $3423
{
	ANIMACJA_KROK
	if (X(zawieszony) & 1)
	{
		if (blokada_ikony_stosu)
			return;
		X(zawieszony) = 0;
		wilk_cel_ikona_stosu();
		return;
	}
	if (X(flagi))
	{
		wilk_ruch_wstecz();
		return;
	}
	wilk_ruch_w_przod();
}

// State 2. Fade out
void obiekt_st02_zanik(void)		// $3536
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	if (X(typ) & 0xF0)
	{
		wilk_grupa_licznik++;
		if (wilk_grupa_licznik >= 3)
		{
			wilk_grupa_aktywna = 0;
			mieso_wyzwolone = 0;
		}
	}
	obiekt_zwolnij();
}

// State 3. Run to the balloon
static void wilk_dobierz_poziom_trudnosci(void)	// $36DE
{
	u8 a = numer_rundy;
	if (a >= 0x10)
		a = 0x0E;
	a = TABK(3737, (u8)(dip_trudnosc + dip_trudnosc + a));
	if (X(z22) & 1)
	{
		if (!--a)
			goto l_3710;
		if (X(z19) & 1)
			if (!--a)
				goto l_3710;
	}
	if (X(b) < 9)
	{
		if (!--a)
			goto l_3710;
		a--;
	}
l_3710:
	if (wilki_pozostale < 4)
		a += 3;
	X(flagi) |= TABK(3727, a);
}

static void balon_utworz(void)			// $379D  Link a free balloon slot to the wolf using the pair ID in C.
{
	Y(aktywny) = 1;
	Y(stan) = 4;
	Y(z20) = rC;
	Y(typ) = 0;
	Y(anim_licz) = 0;
	Y(b_ul) = X(b_ul) + 0x80;
	Y(a_ul) = X(a_ul) + 0x80;
	Y(a) = X(a) - 1;
	Y(b) = X(b) + 1;
	u8 p = poziom_trudnosci;
	if (p >= 8)
		p = 7;
	u8 v = (dip_trudnosc == 7) ? TABK(38AD, p) : TABK(38A5, p);
	if (numer_rundy & 1)
		v = (u8)(0 - v);
	Y(pred_minus) = v;
	X(pred_minus) = v;
	wsk = SLOWOK(38B5, (u8)((X(typ) >> 4) << 1));
	u8 s = X(spec);
	if (s)
		wsk = 0x3952;
	Y(spec) = s;
	Y(anim_lo) = (u8)wsk;
	Y(anim_hi) = (u8)(wsk >> 8);
	Y(licznik) = 0x28;
	zagraj_efekt_04_warunkowo();
}

#ifdef ODSTEP_WILKOW
// Include this wolf in the launch count. The count from m19 is refreshed every fourth tick.
#define ciasno(prog, odlot)	(pas_ile >= (prog) && ((odlot) | pas_odlot))
#endif

static void wilk_przygotuj_start_balonu(void)	// $365D
{
	if (X(spec) & 1)			// Let the last wolf leave only after all other runners have gone.
	{
		u8 c = 0;
		Y_OD(OB_WILKI);
		for (u8 n = 6; n; n--)
		{
			if (Y(stan) == 3)
				c++;
			Y_NAST();
		}
		if (c != 1)
			return;
	}
#ifdef ODSTEP_WILKOW
	else if (ciasno((numer_rundy & 1) ? START_N : START_P, 0))	// Run in place when all sprite slots are taken.
	{
		if (!(X(flagi) & 1))
		{
			u8 a = X(b_ul);			// Undo this tick's movement.
			if (a < X(pred_plus))
				X(b)--;
			X(b_ul) = a - X(pred_plus);
			lot_stoi[xi] = 2;	// Keep animating while the launch area is crowded.
		}
		return;
	}
#endif
	Y_OD(OB_BALONY);			// $3677  Search for a free balloon.
	for (u8 n = 5; n; n--)
	{
		if (Y_WOLNY())
			goto wilk_zlap_balon;
		Y_NAST();
	}
	return;
wilk_zlap_balon:				// $3696
	if (X(typ) & 4)
	{
		fala_indeks_wilka++;
		u8 a = fala_wilki_wstawione;
		if (a)
		{
			fala_wilki_wstawione--;
			wilk_grupa_aktywna = a;
			wilk_grupa_licznik = 0;
		}
	}
	if (!++licznik_wielozadaniowy)
		licznik_wielozadaniowy++;
	rC = licznik_wielozadaniowy;
	X(z20) = rC;
	if (X(typ) & 2)
	{
		X(anim_lo) = 0x94;		// Grab animation B at $3994.
		X(anim_hi) = 0x39;
	}
	else
	{
		X(anim_lo) = 0x88;		// Grab animation A at $3988.
		X(anim_hi) = 0x39;
	}
	X(anim_licz) = 0;
	X(licznik) = 0x28;
	X(stan) = 4;
#ifdef ODSTEP_WILKOW
	pas_ile++;
	pas_odlot = 1;
#endif
	wilk_dobierz_poziom_trudnosci();
	balon_utworz();
}

static void wilk_st03_wstecz_sprawdz(void)	// $3775
{
	if (podstan_gry == 5)
	{
		if (!X(b))
			obiekt_zwolnij();
		return;
	}
	if (X(b) >= 2)
		return;
	X(flagi) = 0;
	if (X(typ) & 2)
		USTAW_ANIM(0x3847)
	else
		USTAW_ANIM(0x3829)
}

static void wilk_wybierz_wiersz_balonu(void)	// $357C
{
	u8 c;
	if (!fala_wilki_wstawione)
	{
		wsk = SLOWOK(35C7, numer_rundy & 0x0E);	// Index by pairs of rounds, wrapping after sixteen.
		c = *ROMW(wsk + (licznik_wielozadaniowy & 7));
	}
	else if (X(typ) & 4)
	{
		wsk = fala_wspolrzedne_wsk_lo | ((u16)fala_wspolrzedne_wsk_hi << 8);
		c = *ROMW(wsk + fala_indeks_wilka);
	}
	else
		goto wilk_zawroc_na_koncu;
#ifdef ODSTEP_WILKOW
	if (fala_wilki_wstawione && X(b) > c && X(b) < 0x14)
		c = X(b);			// A delayed wolf that passed its column takes off from here.
#endif
	if (X(b) == c)				// $3617  At the balloon row.
	{
		if (rB < 0x20)
			wilk_przygotuj_start_balonu();
		return;
	}
wilk_zawroc_na_koncu:				// $359E
	if (X(b) < 0x14)
		return;
	X(flagi) = 1;
	if (X(typ) & 2)
		USTAW_ANIM(0x3856)
	else
		USTAW_ANIM(0x3838)
}

static void wilk_st03_ostatnie_wilki(void)	// $362D  Fewer than three wolves left.
{
	u8 a = X(b);
	if (a < 7)
	{
		if (X(flagi) & 1)
			wilk_st03_wstecz_sprawdz();
		return;
	}
	if (a >= 0x14)
	{
		if (!(X(flagi) & 1))
			wilk_wybierz_wiersz_balonu();
		return;
	}
	if (wilki_dobiegle_licznik >= 0x0E && a < 0x13)
		return;
	if (opoznienie_startu_wilka)
	{
		opoznienie_startu_wilka--;
		return;
	}
	if (rB >= 0x80)
		return;
	opoznienie_startu_wilka = TABK(368E, numer_rundy & 7);
	wilk_przygotuj_start_balonu();
}

static void wilk_st03_bieg_do_balonu(void)	// $355B
{
#ifdef ODSTEP_WILKOW
	if (lot_stoi[xi])
	{
		if (ciasno((numer_rundy & 1) ? START_N : START_P, 0) && podstan_gry == 4)
		{
			ANIMACJA_KROK
			return;
		}
		lot_stoi[xi] = 0;
	}
	if (!X(b) && !X(b_ul) && !X(flagi) && ciasno((numer_rundy & 1) ? WEJSCIE_N : WEJSCIE_P, 1))
		return;				// Hold a new wolf beyond the screen edge.
#endif
	ANIMACJA_KROK
	if (X(flagi))				// $3757  Reverse the run.
	{
		u8 b = (u8)(0 - X(pred_minus)), a = X(b_ul);
		if (a < b)
			X(b)--;
		a += X(pred_minus);
		X(b_ul) = a;
		rB = a;
		if (wilki_pozostale < 3)
			wilk_st03_ostatnie_wilki();
		else
			wilk_st03_wstecz_sprawdz();
		return;
	}
	u8 a = X(b_ul) + X(pred_plus);
	if (a < X(pred_plus))
		X(b)++;
	X(b_ul) = a;
	rB = a;
	if (wilki_pozostale < 3)
		wilk_st03_ostatnie_wilki();
	else
		wilk_wybierz_wiersz_balonu();
}

// State 4. Take the balloon
void wilk_st04_zlap_balon(void)		// $3865
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	X(stan)++;
	X(flagi) &= 0xFE;
	// The address test admits records $8b70 through $8be8 in the fourteen-slot loop.
	if (ADRX_HI < 0x8B || ADRX_LO < 0x70)
		return;
	X(a)--;
	X(b)--;
	// $3884-$38A4  Arcade checksum on counter wrap.
}

// State 5. Fly and shoot
void wilk_wystrzel_pocisk(void)		// $3A6C
{
	licznik_strzalow_wilkow++;
	Y_OD(OB_POCISKI);
	for (u8 n = 3; n; n--)
	{
		if (Y_WOLNY())
			goto wolny;
		Y_NAST();
	}
	return;
wolny:
	wsk = (numer_rundy & 1) ? SLOWOK(3B47, (u8)((((u8)(X(b) - 6) >> 1) & 7) << 1))
				: SLOWOK(3B57, (u8)((((u8)(X(b) - 6) >> 1) & 7) << 1));
	{
		const u8 *p = ROMW(wsk);
		Y(z18) = p[0];
		Y(z19) = p[1];
	}
	Y(flagi) |= 1;
	if ((X(z22) & 0x30) == 0x30)
		USTAW_ANIM(0x39A0)
	else if (X(typ) & 2)
		USTAW_ANIM(0x3979)
	else
		USTAW_ANIM(0x396A)
	X(flagi) -= 0x10;
	Y(aktywny) = 1;
	Y(stan) = 0x0B;
	Y(typ) = 1;
	if (!faza_bonusu)
	{
		Y(anim_lo) = 0xDD;		// Projectile animation at $3bdd.
		Y(anim_hi) = 0x3B;
	}
	else if (numer_rundy & 4)
	{
		Y(anim_lo) = 0x41;		// $4341
		Y(anim_hi) = 0x43;
	}
	else
	{
		Y(anim_lo) = 0x3B;		// $433B
		Y(anim_hi) = 0x43;
	}
	Y(anim_licz) = 0;
	Y(z22) = 0;
	Y(licznik) = 0x13;
	Y(z20) = ADRX_LO;			// Parent wolf.
	Y(z21) = ADRX_HI;
	numer_strzalu_wilka++;
	X(z21) = (numer_rundy & 1) ? TABK(3B3F, numer_strzalu_wilka & 7) : TABK(3B37, numer_strzalu_wilka & 7);
}

static void wilk_warunki_strzalu(void)		// $39E0
{
	if (!(X(flagi) & 0xF0))			// Reject the rare case first. This path preserves field 21.
		return;
	u8 a = wilki_dobiegle_licznik;
	if (a < 0x0E && !(numer_rundy < 6 && zycia_gracza >= 3 && a >= 8))
		if (dip_trudnosc != 7 && X(b) >= 0x10)
			return;
	if (wilk_grupa_aktywna)
		return;
	if (X(z21))
	{
		X(z21)--;
		return;
	}
	a = mama_a_sprajt;			// $3A1D  Compare height with the basket.
	if (!odwroc_ekran_flaga)
		a = (((u8)(0 - a) >> 3) & 0x1F) - 2;
	else
		a = (a >> 3) & 0x1F;
	if (numer_rundy & 1)
		a += 4;
	if (a == X(a))
		wilk_wystrzel_pocisk();
}

static void wilk_st05_lot_gora(void)		// $39BA
{
	u8 b = (u8)(0 - X(pred_minus)), a = X(a_ul);
	if (a < b)
		X(a)--;
	X(a_ul) = a + X(pred_minus);
	b = X(a);
	if (!X(typ))				// $3A51  Burst the balloon at the top.
	{
		if (b >= 2)
			return;
		USTAW_ANIM(0x3BD1);
		X(stan) = 2;
		X(licznik) = 0x28;
		return;
	}
	if (b < 4)				// $3A48  Wolf at the top.
	{
		X(stan) = 0;
		X(licznik) = 0x20;
		return;
	}
	if (b < 0x10)
		return;
	wilk_warunki_strzalu();
}

static void wilk_st05_lot_balonem(void)		// $39AF
{
	ANIMACJA_KROK
	if ((numer_rundy & 1) || (X(flagi) & 1))
	{
		wilk_st05_lot_gora();
		return;
	}
	u8 a = X(a_ul) + X(pred_minus);		// $3B8E  Fly down.
	if (a < X(pred_minus))
		X(a)++;
	X(a_ul) = a;
	u8 b = X(a);
	if (!X(typ))
	{
		if (b >= 0x1B)
			obiekt_zwolnij();
		return;
	}
	if (b >= 0x1D)				// $3BAE  Landing.
	{
		X(stan)++;
		X(aktywny) = 0;
		X(zawieszony) = 1;
		X(flagi) &= 0xFE;
		X(pred_plus) = 0x20;
		X(z20) = 0;
		USTAW_ANIM(0x3829);
		return;
	}
	wilk_warunki_strzalu();
}

// States 6 and 7. Run along the ground and take a piglet
static void wilk_dotarl_na_koniec(void)		// $3C3B
{
	liczba_swinek_zabranych++;
	wilki_zywe--;
	wilki_dobiegle_licznik++;
	u8 t = X(typ) & 0xF0;
	obiekt_zwolnij();
	if (!t)
		return;
	if (fala_zliczanie_zablokowane)
		return;
	wilk_grupa_licznik++;
	if (wilk_grupa_licznik < 2)
		return;
	wilk_grupa_aktywna = 0;
	mieso_wyzwolone = 0;
	fala_prog = 0;
	fala_wolne_sloty = 0;
	opoznienie_wypuszczania = 2;
	fala_zliczanie_zablokowane = 2;
	// $3C72-$3C91  Arcade checksum.
}

void wilk_st06_bieg_po_ziemi(void)	// $3BE3
{
	obiekt_krok_animacji();
	if (X(flagi) & 1)			// $3C10  Carry the partner addressed by fields 20 and 21.
	{
		// Keep the slot in a local variable across both writes.
		u8 b = (u8)(0 - X(pred_minus)), a = X(b_ul), w = X(b);
		if (a < b)
			w--;
		a += X(pred_minus);
		X(b_ul) = a;
		X(b) = w;
		y_z_adresu();
		Y(b_ul) = a;
		Y(b) = w;
		if (w & 0x1F)
			return;
		wilk_dotarl_na_koniec();
		return;
	}
	u8 a = X(b_ul) + X(pred_plus);
	if (a < X(pred_plus))
		X(b)++;
	X(b_ul) = a;
	if (X(b) < 0x1F)
		return;
	wilk_dotarl_na_koniec();
}

void wilk_st07_porywa_prosiaka(void)	// $3C92  Take a piglet.
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	Y_OD(OB_SPECJALNE);
	for (u8 n = 4; n; n--)
	{
		if (!(Y(aktywny) | Y(zawieszony)))	// $3CAE  Test the whole status byte.
		{
			Y(zawieszony) = 1;
			Y(stan) = 0x10;
			Y(anim_lo) = 0x0F;	// Piglet animation at $3d0f.
			Y(anim_hi) = 0x3D;
			Y(anim_licz) = 0;
			X(stan) = 6;
			X(flagi) = 1;
			X(pred_minus) = 0xE8;
			USTAW_ANIM(0x3838);
			Y(a) = X(a) - 1;
			Y(a_ul) = X(a_ul);
			Y(b) = X(b) + 1;
			Y(b_ul) = X(b_ul);
			Y(flagi) = 1;
			Y(pred_minus) = 0xE8;
			obiekt_iy_krok_animacji();
			X(z20) = ADRY_LO;
			X(z21) = ADRY_HI;
			return;
		}
		Y_NAST();
	}
	X(licznik) = 0x10;
}

// States 8 through 10. Hits and scoring
static void wilk_st10_trafiony_koniec(void)	// $3D8F
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	obiekt_zwolnij();
}

void wilk_zaczyna_upadek(void)		// $3D99  Fall after losing a balloon.
{
	wsk = SLOWOK(4076, (u8)((X(typ) & 3) * 2 - 2));
	USTAW_ANIM(wsk);
	X(pred_plus) = 0x40;
	X(stan) = 0x0F;
	dzw = 2;				// Effect 2 at $0ed6.
	dzwiek_kolejka_wstaw(dzw);
}

static void wilk_st09_trafiony_czekanie(void)	// $3D5C
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	u8 c = X(z22);
	if (c == 7)
	{
		wilk_zaczyna_upadek();
		return;
	}
	kol_d = 3;
	kol_e = 0x12 + (c ? c - 1 : 0);
	kolejka_wstaw(kol_d, kol_e);
	if (c == 4)
	{
		wsk = SLOWOK(3E49, 8);
		USTAW_ANIM(wsk);
		X(licznik) = 0x30;
	}
	X(z19) = c + 1;
	X(stan)++;
	wilk_st10_trafiony_koniec();
}

// Keep this routine out of line. Inlining can lose the field 23 load and select the wrong
// explosion frame.
#ifndef HOST
__noinline
#endif
static void wilk_st08_trafiony(void)		// $3D18
{
	u8 b = 0x20, c = X(z23), a = lancuch_trafien;
	if (a)
	{
		c = X(z18) + 1;
		if (c)
		{
			if (a >= 4)
				a = 3;
			c = a + 6;
			kol_d = 3;
			kol_e = 0x0F + c;
			kolejka_wstaw(kol_d, kol_e);
			b = 0x38;
		}
	}
	X(licznik) = b;
	a = c;
	if (X(typ) & 2)
	{
		c++;
		a = c;
		if (lancuch_trafien)
			a = c + 3;
	}
	wsk = SLOWOK(3DD3, (u8)(a << 1));
	USTAW_ANIM(wsk);
	X(stan)++;
	wilk_st09_trafiony_czekanie();
}

// States 11 and 12. Wolf projectiles
static void lot_wybuch_i_zanik(void)		// $3EE1
{
	USTAW_ANIM(0x40B4);
	X(licznik) = 0x0A;
	X(stan) = 2;
	X(aktywny) = 0;
	X(zawieszony) = 1;
}

void obiekt_st12_lot(void)		// $3E9C
{
	obiekt_krok_animacji();
	if (X(zawieszony) & 1)			// $3F1D  Follow the motion list.
	{
		u16 hl = X(z18) | ((u16)X(z19) << 8);
		const u8 *p = ROMW(hl);
		u8 c = p[0];
		if (c == 0xEE)
			p++;
		else
			hl += 2;
		u8 a = X(b_ul);
		if (a < p[0])
			X(b)--;
		X(b_ul) = a - p[0];
		a = p[1] + X(a_ul);
		if (a < p[1])
			X(a)++;
		X(a_ul) = a;
		X(z18) = (u8)hl;
		X(z19) = (u8)(hl >> 8);
		if (X(a) >= 0x1E)
			lot_wybuch_i_zanik();
		return;
	}
	u8 h = X(z19);
	u8 a = X(b_ul) + X(z18);
	X(b_ul) = a;
	if (a < X(z18))
		X(b)++;
	if (X(flagi) & 1)			// Rising.
	{
		if (h < 2)
		{
			X(flagi) &= 0xFE;
			X(z19) = 0;
			return;
		}
		h -= 2;
		a = X(a_ul);
		if (a < h)
			X(a)--;
		X(a_ul) = a - h;
		X(z19) = h;
	}
	else					// Falling.
	{
		if (!(++X(z22) & 3))
			return;
		h++;
		X(z19) = h;
		a = h + X(a_ul);
		X(a_ul) = a;
		if (a < h)
			X(a)++;
	}
	if ((X(b) & 0x1F) < 0x1A)		// $3ED3  Check for impact with the ground.
		return;
	if (X(b_ul) >= 0xA0)
		return;
	lot_wybuch_i_zanik();
}

void obiekt_st11_lot_start(void)		// $3E69
{
	if (--X(licznik))
		return;
	y_z_adresu();				// The parent wolf must be in state 5 or 6.
	u8 s = Y(stan);
	if (s < 5 || s >= 7)
	{
		obiekt_zwolnij();
		return;
	}
	X(a_ul) = Y(a_ul);
	X(a) = Y(a) - 1;
	X(b_ul) = Y(b_ul);
	X(b) = Y(b);
	X(z21) = 0;
	X(stan)++;
	obiekt_st12_lot();
}

// States 13 through 15. Falling wolves
u8 wilk_spadek_o_predkosc(void)		// $3FD5  Add field 9 to A with carry. Return carry while the integer part is below $1e.
{
	u8 a = X(a_ul) + X(pred_plus);
	if (a < X(pred_plus))
		X(a)++;
	X(a_ul) = a;
	return X(a) < 0x1E;
}

void wilk_st15_spadanie(void)		// $3F7C
{
	obiekt_krok_animacji();
	if (wilk_spadek_o_predkosc())
		return;
	wsk = SLOWOK(40A4, (u8)((X(typ) & 3) * 2 - 2));
	USTAW_ANIM(wsk);
	X(stan) = 2;
	X(licznik) = 0x20;
	dzw = 0x82;				// Stop effect 2 and play effect 3 ($0eda).
	dzwiek_kolejka_wstaw(dzw);
	dzw = 3;
	dzwiek_kolejka_wstaw(dzw);
	wilki_zywe--;
	if (X(spec) & 1)			// $3FB1  Last wolf landing.
	{
		wilki_pozostale = 0;
		licznik_wilkow_rysuj();
		// $3FB8-$3FD4  Arcade checksum.
		return;
	}
	if (!wilki_pozostale)
		return;
	wilki_pozostale--;
	licznik_wilkow_rysuj();
}

void wilk_st14_spadanie_pauza(void)	// $3F72
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	X(stan)++;
	wilk_st15_spadanie();
}

void wilk_st13_spadanie_start(void)	// $3F5C
{
	wsk = SLOWOK(4072, (u8)((X(typ) & 3) * 2 - 2));
	USTAW_ANIM(wsk);
	X(pred_plus) = 0x40;
	X(stan)++;
	wilk_st14_spadanie_pauza();
}

// State dispatch
void wilk_krok_automatu(void)		// $338A
{
	if (!((X(aktywny) | X(zawieszony)) & 1))
		return;
	u8 st = X(stan) & 0x1F;
	if (st == 5)					// Take the common case of airborne wolves and balloons first.
	{
#ifdef ODSTEP_WILKOW
		if (lot_stoi[xi] & 1)
			return;
#endif
		wilk_st05_lot_balonem();
		return;
	}
	switch (st)
	{
	case 0: wilk_st00_pauza_start(); break;
	case 1: wilk_st01_bieg(); break;
	case 2: obiekt_st02_zanik(); break;
	case 3: wilk_st03_bieg_do_balonu(); break;
	case 4: wilk_st04_zlap_balon(); break;
	case 6: wilk_st06_bieg_po_ziemi(); break;
	case 7: wilk_st07_porywa_prosiaka(); break;
	case 8: wilk_st08_trafiony(); break;
	case 9: wilk_st09_trafiony_czekanie(); break;
	case 10: wilk_st10_trafiony_koniec(); break;
	case 11: obiekt_st11_lot_start(); break;
	case 12: obiekt_st12_lot(); break;
	case 13: wilk_st13_spadanie_start(); break;
	case 14: wilk_st14_spadanie_pauza(); break;
	case 15: wilk_st15_spadanie(); break;
	// State 16 only checked the arcade ROM at $3fe9. Higher values have no action.
	}
}

void obiekt_st16_suma_rom(void)			// $3FE9  State 16 has no work on the C64.
{
}

void obiekt_ustaw_animacje(u16 de)		// $381E  Install the script at DE and clear its countdown.
{
	X(anim_lo) = (u8)de;
	X(anim_hi) = (u8)(de >> 8);
	X(anim_licz) = 0;
}

void obiekty4_petla(void)			// $40BD  Update the four records starting at $8c30.
{
#ifndef HOST
#pragma unroll(full)
#endif
	for (u8 i = OB_SPECJALNE; i < OB_SPECJALNE + 4; i++)
		if ((f_aktywny[i] | f_zawieszony[i]) & 1)	// Skip inactive objects.
		{
			xi = i;
			ob4_krok_automatu();
		}
	xi = OB_SPECJALNE + 4;
}
