// Attract mode, score table, cast and free play.
// ROM $0899-$0C4D
#include "pamiec.h"
#include "procedury.h"

#define ZAPISZ16(a, v)	{ u16 v16_ = (v); MEM(a) = (u8)v16_; MEM((a) + 1) = (u8)(v16_ >> 8); }

u16 slowo_z_tablicy(u8 a, u16 hl)		// $0C45  Fetch DE at HL + 2*A. The doubled index wraps at 256.
{
	hl += (u8)(a << 1);
	return (u16)bajt_czytaj(hl) | ((u16)bajt_czytaj(hl + 1) << 8);
}

// Opening sequence
void atrakcja_0_start(void)			// $08B3  Restart the wipe and clear demo objects.
{
	flaga_zerowana_bez_odczytu = 0;
	wymaz_ekran_start();
	atrakcja_podstan++;
	tryb_gry = 0;
	zeruj_sprajty_i_obiekty();
	rysuj_1up();
}

void atrakcja_1_wymaz(void)			// $08E9  Set the copyright colours and draw text records $11 and $0b.
{
	if (!wymaz_ekran_krok(0x1D))
		return;
	wymaz_ekran_start();
	ustaw_kolory_kolumn(T_kolory_konami);	// $0859
	pokaz_kredyty_lub_free_play();
	kolejka_wstaw(6, 0x11);			// '(c) KONAMI 1982'
	kolejka_wstaw(6, 0x0B);			// 'PLAY'
	atrakcja_podstan = 7;
}

void atrakcja_2_wymaz(void)			// $092C  Erase the screen in strips of 25, then queue the rankings.
{
	if (!wymaz_ekran_krok(0x19))
		return;
	wymaz_ekran_start();
	atrakcja_podstan++;
	zeruj_sprajty_i_obiekty();
	ustaw_kolory_kolumn(T_kolory_ranking_wynikow);	// $07D9
	kolejka_wstaw(6, 0x8B);			// Erase PLAY.
	kolejka_wstaw(6, 0x8E);			// Erase the title.
	kolejka_wstaw(2, 0);			// Show rankings.
}

void atrakcja_3_czekaj(void)			// $0986  Hold the table before the next wipe.
{
	if (--atrakcja_licznik != 0)
		return;
	zeruj_sprajty_i_obiekty();
	wymaz_ekran_start();
	atrakcja_podstan++;
}

// Cast list
static void rysuj_blok_2x2(u16 hl, const u8 *p)	// $0A40  Draw four characters clockwise from HL.
{
	u8 *w = ZAPIS(hl);
	w[0] = p[0];
	w[1] = p[1];
	w[0x21] = p[2];
	w[0x20] = p[3];
}

void ramka_animacja_krok(u16 hl)		// $0A28  Advance the two-frame icon every ten ticks. HL points at $8d41.
{
	MEM(hl) = 0x0A;
	u8 l = (u8)hl;
	u16 h = hl & 0xFF00;
	l--;					// DEC L wraps only the low byte. Keep the decrement separate from the high byte.
	hl = h | l;
	u8 a = MEM(hl);
	u8 n = a;
	n++;
	MEM(hl) = n;
	const u8 *p = ROMW(SLOWOK(26F6, (u8)((a & 3) << 1)));	// Read the next winch pattern.
	rysuj_blok_2x2(0x866A, p);
	rysuj_blok_2x2(0x86AA, p);
}

void postacie_krok_i_sprajty(void)		// $09F8  Animate four cast members in consecutive balloon slots.
{
	for (xi = OB_BALONY; xi < OB_BALONY + 4; xi++)
		obiekt_krok_animacji();
	obiekty_do_sprajtow();
}

void atrakcja_4_character(void)			// $099C  Draw the heading, cast and frame before advancing the characters.
{
	if (!wymaz_ekran_krok(0x19))
		return;
	ustaw_kolory_kolumn(T_kolory_character);	// $07B9
	kolejka_wstaw(6, 0x0D);			// '- CHARACTER -'
	wypelnij_bajtami(0, 0, ADR_OB0 + 24 * OB_BALONY);	// 256 bytes starting at $8b70.
	for (u8 i = 0; i < 4; i++)		// Four positions at $0a7e and four animation pointers at $0a76.
	{
		u8 x = OB_BALONY + i;
		f_b[x] = TABK(0A7E, 2 * i);
		f_a[x] = TABK(0A7E, 2 * i + 1);
		f_anim_lo[x] = TABK(0A76, 2 * i);
		f_anim_hi[x] = TABK(0A76, 2 * i + 1);
		f_anim_licz[x] = 0;
	}
	const u8 *z = ROMW(0x0A72);		// Clear the attributes of both 2 by 2 blocks.
	rysuj_blok_2x2(0x82AA, z);
	rysuj_blok_2x2(0x826A, z);
	ramka_animacja_krok(A_licznik_wielozadaniowy);	// Start the animated frame at $0a25.
	ZAPISZ16(A_atrakcja_tekst_wskaznik, T_tab_opisy_postaci);	// $0A87
	ZAPISZ16(A_atrakcja_kursor, 0x8648);	// Video RAM + $248.
	atrakcja_licznik = 0x32;
	atrakcja_podstan++;
	atrakcja_znakow_w_wierszu = 0x0D;
	atrakcja_wierszy = 5;
	postacie_krok_i_sprajty();		// Fall through to $09f8.
}

void atrakcja_5_pisz_opis(void)			// $0AC8  Type one character every other tick. Pause after thirteen.
{
	if (--licznik_wielozadaniowy == 0)
		ramka_animacja_krok(A_licznik_wielozadaniowy);
	postacie_krok_i_sprajty();
	if (--atrakcja_licznik != 0)
		return;
	atrakcja_licznik = 2;
	u16 hl = MEM16(A_atrakcja_tekst_wskaznik);
	u8 a = R(hl);
	ZAPISZ16(A_atrakcja_tekst_wskaznik, hl + 1);
	hl = MEM16(A_atrakcja_kursor);
	*ZAPIS(hl) = a;
	ZAPISZ16(A_atrakcja_kursor, hl - 0x20);
	if (--atrakcja_znakow_w_wierszu != 0)
		return;
	atrakcja_znakow_w_wierszu = 0x0D;
	atrakcja_licznik = 0x14;
	atrakcja_podstan++;			// Pause between lines.
}

void atrakcja_6_pauza_i_kontrola(void)		// $0B32  After the fifth line, start the demo in state 3.
{
	if (--licznik_wielozadaniowy == 0)
		ramka_animacja_krok(A_licznik_wielozadaniowy);
	postacie_krok_i_sprajty();
	if (--atrakcja_licznik != 0)
		return;
	atrakcja_licznik = 1;
	atrakcja_podstan--;			// Resume typing.
	u16 de = SLOWOK(0BAB, (u8)((u8)(atrakcja_wierszy - 1) << 1));
	ZAPISZ16(A_atrakcja_kursor, de);
	if (--atrakcja_wierszy != 0)
		return;
	atrakcja_licznik = 0x96;
	atrakcja_podstan = 0;
	ZAPISZ16(A_atrakcja_suma_ptr, 0);	// $0B9D-$0BA0  Clear the low checksum pointer and throw counter.
	stan_gry = 3;				// Demo play.
	nowa_gra_inicjuj();
}

// State 1 dispatch and common exit
void stan1_wspolny_koniec(void)			// $0BB5  Read Start and the credit counter.
{
	if (przelicznik_coin1 == 0x0F)		// Free play.
	{
		u8 a = wejscie_in0;
		if (a & 0x08)			// START1
		{
			dzwiek_wycisz_wszystko();
			start_gry(0);
			return;
		}
		if (a & 0x10)			// START2
		{
			dzwiek_wycisz_wszystko();
			start_dwoch_graczy();
		}
		return;
	}
	if (kredyty == 0)
		return;
	stan_gry++;				// The increment at $0c1c is unconditional.
	podstan_gry = 0;
}

void stan1_atrakcja(void)			// $0899  Run the substate before checking for Start.
{
	switch (atrakcja_podstan)
	{
	case 0: atrakcja_0_start(); break;
	case 1: atrakcja_1_wymaz(); break;
	case 2: atrakcja_2_wymaz(); break;
	case 3: atrakcja_3_czekaj(); break;
	case 4: atrakcja_4_character(); break;
	case 5: atrakcja_5_pisz_opis(); break;
	case 6: atrakcja_6_pauza_i_kontrola(); break;
	case 7: atrakcja_7_las_scena(); break;
	case 8: atrakcja_8_balony(); break;
	}
	stan1_wspolny_koniec();
}
