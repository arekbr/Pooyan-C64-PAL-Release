// The four special objects at $8c30 and the scene decoder.
// ROM $40D0-$43E0
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])

// Low and high bytes of the scene pointers
#define SC_CEL_ATR	0x8F43		// Colour destination.
#define SC_ZRODLO_ATR	0x8F45		// Attribute stream.
#define SC_CEL_KODY	0x88B8		// Video destination.
#define SC_ZRODLO_KODY	0x88BA		// Character stream.

static void ob4_bieg_e(void)		// $425C  Run forwards with attribute $44 and no target row.
{
	wilk_wiersz_celu = 0xFF;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_e);
}

static void ob4_bieg_f(void)		// $423A  Reverse direction and use attribute $c4.
{
	wilk_wiersz_celu = 0;
	obiekt_ustaw_animacje(T_anim_wilk_bieg_f);
}

// States 0 to 2, 8 and 9
void ob4_st00_pauza_start(void)		// $4103
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	X(stan)++;
	X(z19) = 0;
	// $4111-$4136  Arcade checksum starting at $557f.
}

void ob4_st02_zanik(void)		// $416F
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	obiekt_zwolnij();
}

void ob4_st01_lot_do_celu(void)		// $4137
{
	obiekt_krok_animacji();
	u8 b = (u8)(0 - X(pred_minus));
	u8 a = X(a_ul);
	if (a < b)
		X(a)--;
	a += X(pred_minus);
	X(a_ul) = a;
	if (X(a) >= 3)
		return;
	a = X(z23);
	ob4_numer_trafienia = (u8)(a + 1);
	X(stan) = 2;
	X(licznik) = 0x18;
	obiekt_ustaw_animacje(slowo_z_tablicy(a, T_tab_anim_wybuch_punkty));
}

void ob4_st09_wybuch_punkty(void)	// $418D
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	u8 a = X(z22);
	u8 c = a;
	if (a)
		a--;
	kolejka_wstaw(0x03, (u8)(0x12 + a));	// RST $38 queues awards 18 through 24.
	X(licznik) = 1;
	c++;
	X(z19) = c;
	X(stan) = 2;
	ob4_st02_zanik();			// Jump to $416f.
}

void ob4_st08_wybuch_start(void)	// $417A
{
	obiekt_ustaw_animacje(slowo_z_tablicy(X(z23), T_tab_anim_wybuch_punkty));
	X(licznik) = 0x30;
	X(stan)++;
	ob4_st09_wybuch_punkty();		// Continue into state 9.
}

// State 11. Run and throw
u8 ob4_wyrzuc_obiekt(void)		// Return 1 to stop the caller once the slot in yi is filled.
{
	if ((f_aktywny[yi] | f_zawieszony[yi]) & 1)
		return 0;
	f_aktywny[yi] = 1;
	f_stan[yi] = 0x0D;
	for (u8 k = 3; k < 7; k++)			// Copy both coordinates from the wolf.
		f_ob[k][yi] = f_ob[k][xi];
	f_pred_plus[yi] = 0x2A;
	f_pred_minus[yi] = 0xD6;			// -$2A
	u8 a = (u8)(((numer_rundy >> 1) - 1) & 0x03);
	anim_ustaw_obiekt_iy(slowo_z_tablicy(a, T_tab_anim_rzucany));
	c30_rzut_oczekuje = 0;
	obiekt_ustaw_animacje(0x4347);
	X(licznik) = 0x30;
	f_licznik[yi] = 4;
	X(stan)++;
	return 1;
}

static void ob4_rzut_szukaj_slotu(void)	// $42C9  Look for one of three free records at $8c48.
{
	yi = OB_RZUCANE;
	for (u8 b = 3; b; b--)
	{
		if (ob4_wyrzuc_obiekt())
			return;
		yi++;
	}
}

void ob4_rzut_warunki(u8 a)		// $4290  A is the wolf's row, the low five bits of field 6.
{
	if (a < 5)
		return;
	if (!c30_rzut_oczekuje)
	{
		if (c30_rzut_odliczanie)
		{
			c30_rzut_odliczanie--;
			return;
		}
		if (wilki_pozostale >= 8)
		{
			u8 b = c30_wariant;
			yi = OB_WILKI;
			for (;;)
			{
				if (f_a[yi] == 7)
					break;
				yi++;
				if (!--b)
					return;
			}
		}
		c30_rzut_odliczanie = c30_rzut_interwal;	// $42C0
		c30_rzut_oczekuje = c30_rzut_interwal;
	}
	ob4_rzut_szukaj_slotu();
}

void ob4_st11_bieg_i_rzut(void)		// $4221
{
	obiekt_krok_animacji();
	u8 a;
	if (!(X(flagi) & 1))
	{
		wilk_ruch_w_przod();
		a = X(b) & 0x1F;
		if (a < 0x14)			// Keep running below row $14.
		{
			ob4_rzut_warunki(a);
			return;
		}
		X(flagi) = 1;			// Turn back.
		ob4_bieg_f();
		return;
	}
	wilk_ruch_wstecz();			// $4244
	a = X(b) & 0x1F;
	if (a >= 0x0A)
	{
		ob4_rzut_warunki(a);
		return;
	}
	if (wilki_pozostale >= 2)		// $4254  Fewer than two marks the end of the wave.
	{
		X(flagi) = 0;
		ob4_bieg_e();
		return;
	}
	if (a >= 2)
		return;
	obiekt_zwolnij();
}

void ob4_st12_przerwa_po_rzucie(void)	// $4350
{
	obiekt_krok_animacji();
	if (--X(licznik))
		return;
	X(stan)--;
	if (!(X(flagi) & 1))
		ob4_bieg_e();
	else
		ob4_bieg_f();
}

void ob4_st13_rzucany_spada(void)	// $4364
{
	if (X(licznik))
	{
		X(licznik)--;
		return;
	}
	obiekt_krok_animacji();
	if (wilk_spadek_o_predkosc())
		return;
	obiekt_zwolnij();
}

// State dispatch
void ob4_krok_automatu(void)		// The seventeen entries at $40e1 become a switch.
{
	if (!((f_aktywny[xi] | f_zawieszony[xi]) & 1))
		return;
	u8 s = f_stan[xi] & 0x1F;
	if (s >= 0x11)
		return;
	switch (s)
	{
	case 0:
		ob4_st00_pauza_start();
		break;
	case 1:
		ob4_st01_lot_do_celu();
		break;
	case 2:
		ob4_st02_zanik();
		break;
	case 8:
		ob4_st08_wybuch_start();
		break;
	case 9:
		ob4_st09_wybuch_punkty();
		break;
	case 11:
		ob4_st11_bieg_i_rzut();
		break;
	case 12:
		ob4_st12_przerwa_po_rzucie();
		break;
	case 13:
		ob4_st13_rzucany_spada();
		break;
	default:			// States 3 to 7, 10 and 14 to 16 return immediately.
		break;
	}
}

// Draw the scene
static void slowo_zapisz(u16 adr, u16 w)
{
	MEM(adr) = (u8)w;
	MEM(adr + 1) = (u8)(w >> 8);
}

void scena_rysuj_wiersz(void)		// $4381  Decode one row of 29 cells.
{
	u8 b = 0x1D;
	u16 hl, de;
	zaslona = ZASLONA_KROKI;
	u8 kody = wilki_atak_wskazniki;		// Zero selects attributes. Other values select character codes.
	if (!kody)
	{
		hl = MEM16(SC_CEL_ATR);
		de = MEM16(SC_ZRODLO_ATR);
	}
	else
	{
		hl = MEM16(SC_CEL_KODY);
		de = MEM16(SC_ZRODLO_KODY);
	}
	{
		const u8 *p0 = ROMW(de), *p = p0;	// Each stream occupies a contiguous part of the table.
		u8 *w0 = ZAPIS(hl), *w = w0;
		u8 nowy = 0;
		for (;;)
		{
			u8 a = *p;
			if (a == 0x10)			// Follow $10 with a count of cells to skip.
			{
				u8 c = p[1];
				w += c;
				p += 2;
				b = (u8)(b - c);
				if (b)
					continue;
				w += 3;
				break;
			}
			if (a == 0xFF)			// Read the next destination and row increment. End this pass without the normal three-cell gap.
			{
				hl = (u16)p[1] | ((u16)p[2] << 8);
				scena_licznik_wierszy = (u8)(scena_licznik_wierszy + p[3]);
				p += 4;
				nowy = 1;
				break;
			}
			*w = a;
			p++;
			w++;
			if (--b)
				continue;
			w += 3;				// Advance a full 32-cell row.
			break;
		}
		de += (u16)(p - p0);
		if (!nowy)
			hl += (u16)(w - w0);
	}
	if (!wilki_atak_wskazniki)
	{
		slowo_zapisz(SC_CEL_ATR, hl);
		slowo_zapisz(SC_ZRODLO_ATR, de);
	}
	else
	{
		slowo_zapisz(SC_CEL_KODY, hl);
		slowo_zapisz(SC_ZRODLO_KODY, de);
	}
}
