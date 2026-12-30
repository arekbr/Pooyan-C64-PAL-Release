// State 3 covers a game in progress, including the bonus stages and the high score table.
// ROM $1583-$20D3
#include "pamiec.h"
#include "procedury.h"

// The original branches here from substates 6, 7 and 14.
static void po_tabeli_przelacz_gracza(void);
static void koniec_gry_obu_graczy(void);
static void powrot_do_atrakcji(void);

static void pisz16(u16 adr, u16 v)		// Write a little-endian word.
{
	MEM(adr) = (u8)(v & 0xFF);
	MEM(adr + 1) = (u8)(v >> 8);
}

static void kopiuj_ram(u16 dst, u16 src, u8 n)	// LDIR within ordinary RAM, outside the object records.
{
	for (u8 i = 0; i < n; i++)
		MEM(dst + i) = MEM(src + i);
}

static u8 daa_dodaj(u8 a, u8 k)			// Add two BCD numbers and apply DAA.
{
	u8 s = (u8)(a + k);
	u8 popr = 0;
	if (((a & 0x0F) + (k & 0x0F)) > 0x0F || (s & 0x0F) > 9)
		popr = 6;
	if ((u16)a + k > 0xFF || s > 0x99)
		popr |= 0x60;
	return (u8)(s + popr);
}

static u8 bcd_z_licznika(u8 b)			// Count in decimal from zero. B=0 makes 256 passes.
{
	u8 a = 0;
	u8 n = b;
	do
		a = daa_dodaj(a, 1);
	while (--n);
	return a;
}

// $1583  Blink the bonus heading. Both bonus routines keep the incoming value of C.
u8 bonus_mrugaj_napis(void)
{
	u8 b = (u8)(licznik_mrugania + 1);
	licznik_mrugania = b;
	if (b & 0x0F)
		return 0;
	kolejka_wstaw(6, (b & 0x10) ? 0xB5 : 0x35);
	return 0;
}

// $15D1  Pass E from the substate to the round reset and event 8.
static void stan3_po_podstanie(u8 e)
{
	if (tryb_gry)
		return;
	if (przelicznik_coin1 == 0x0F)
	{
		stan1_wspolny_koniec();			// Jump to $0bb5.
		return;
	}
	if (kredyty == 0)
		return;
	stan_gry = 2;
	podstan_gry = 0;
	runda_zeruj_stan(e);
	zeruj_sprajty_i_obiekty();
	u16 hl = 0x855F;				// Eight spaces at video RAM + $15f, stride -$20.
	for (u8 b = 0; b < 8; b++)
	{
		MEM(hl) = 0x10;
		hl -= 0x20;
	}
}

// $19BC  Clear objects
void zeruj_obiekty(void)				// The 512 bytes at $8a80 cover slots 0 through 20 and fields 0 through 7 of slot 21.
{
	ob_zeruj(0, 21);
	for (u8 p = 0; p < 8; p++)
		f_ob[p][21] = 0;
}

// $1601  Substate 0
void podstan00_start_rundy(void)
{
	if (!zeruj_i_wymaz_krok())
		return;
	wymaz_ekran_start();
	zeruj_obiekty();
	odliczanie_utworu_zakonczone = 0;
	wypelnij_bajtami(0, 0xC0, 0x8D23);
	wypelnij_bajtami(0, 0x0C, 0x8E21);
	skala_odliczanie = 0;
	ram_8F17 = 0;
	u8 a = 2;
	if (tryb_dwoch_graczy)
	{
		a = ram_89E3;				// The test leaves the flag in A.
		if (a == 0)
		{
			ram_89E3 = 1;
			u8 g = (u8)(gracz_biezacy - 1);
			if (!dip_obudowa_pionowa)
				odwroc_ekran_flaga = g;
			kolejka_wstaw(6, g ? 2 : 3);
			ustaw_kolory_kolumn(T_kolory_high_score_i_push_start);
			a = 0x80;
		}
	}
	licznik_podstanu = a;
	podstan_gry++;
	kopiuj_ram(0x8900, gracz_biezacy ? 0x8980 : 0x8940, 0x3F);
	if (liczba_swinek_zabranych)
		skala_wilki_pokazane = (u8)(liczba_swinek_zabranych - 2);
	if (ram_8906)
		return;
	ram_8905 = 0;
	ram_890A = 0;
}

// $16B7  Substate 1
void podstan01_przygotuj_scene(void)
{
	if (--licznik_podstanu)
		return;
	wymaz_ekran_start();
	komunikat_poczatku_rundy();
	if (faza_bonusu & 1)
	{
		podstan_gry = 0x10;
		return;
	}
	scena_licznik_wierszy = 0;
	zdarz_01_zycia();
	u16 hl, de;					// HL selects tile codes and DE selects attributes.
	if (faza_bonusu)
	{
		if (numer_rundy & 2)
		{
			hl = T_scena_bonus_a_kafle;
			de = T_scena_bonus_a_atrybuty;
		}
		else
		{
			hl = T_scena_bonus_b_kafle;
			de = T_scena_bonus_b_atrybuty;
		}
	}
	else
	{
		u8 nr = numer_rundy;
		u8 wybrano = 0;
		if (!przerywnik_zrobiony && tryb_gry)
		{
			if (nr & 1)
			{
				hl = T_scena_laka_kafle;
				de = T_scena_laka_atrybuty;
				wybrano = 1;
			}
			else if (nr == 0)
			{
				hl = T_scena_tytul_kafle;
				de = T_scena_tytul_atrybuty;
				wybrano = 1;
			}
		}
		if (!wybrano)
		{
			if (!(nr & 1))
			{
				hl = T_scena_las_kafle;
				de = T_scena_las_atrybuty;
			}
			else
			{
				hl = T_scena_skaly_kafle;
				de = T_scena_skaly_atrybuty;
			}
		}
	}
	pisz16(A_scena_zrodlo_atrybuty, de);
	pisz16(A_scena_zrodlo_kody, hl);
	pisz16(A_scena_cel_kody, 0x8442);		// Video RAM + $042.
	pisz16(A_scena_cel_atrybuty, 0x8042);		// Colour RAM + $042.
	opoznienie_wypuszczania = 0x20;
	podstan_gry++;
	kolejka_wstaw(6, 0x83);
}

// $175D  Substate 2
void podstan02_rysuj_scene(void)
{
	scena_rysuj_wiersz();
	if (++scena_licznik_wierszy != 0x1C)
		return;
	scena_licznik_wierszy = 0;
	u8 a = wilki_atak_wskazniki;			// $8920  The first pass writes tile codes and the second writes attributes.
	wilki_atak_wskazniki = (u8)(a + 1);
	if (a == 0)
		return;
	wilki_atak_wskazniki = 0;
	if (!faza_bonusu)
	{
		if (!przerywnik_zrobiony)
		{
			u8 nr = numer_rundy;
			if (tryb_gry && ((nr & 1) || nr == 0))
			{
				podstan_gry = 0x0D;
				return;
			}
			przerywnik_zrobiony = 1;
			liczba_swinek_zabranych = 2;
		}
		rysuj_naglowek_rundy();
		rysuj_zycia();
		scena_rysuj_klocki_wilkow();
		ram_8A91 = 0x10;
		scenografia_odliczanie = 0x10;
		drabina_licznik_klatek = 0x10;
		tory_inicjuj_rundy();
		obiekty_do_sprajtow();
	}
	podstan_gry = 3;
}

// $17C1  Substate 3
void podstan03_ustaw_obiekty(void)
{
	u16 de = 0x84F6;
	u16 hl;
	if (!faza_bonusu && (numer_rundy & 1))
		hl = T_obiekty_gracza_pozycje_a;
	else
	{
		hl = T_obiekty_gracza_pozycje_b;
		de = 0x84E9;
	}
	pisz16(A_lina_wskaznik_kafla, de);
	const u8 *p = ROMW(hl);
	for (u8 k = 0; k < 4; k++)
	{
		f_aktywny[k] = 1;
		f_a[k] = p[2 * k];
		f_b[k] = p[2 * k + 1];
	}
	xi = OB_MAMA;
	if (!odwroc_ekran_flaga)
		f_b[0] = (u8)(f_b[0] - 2);
	pisz16(A_mama_anim_wskaznik, T_mama_skrypt_anim_a);
	mama_animacja_krok();
	if (!faza_bonusu)
	{
		if (!tryb_gry && mieso_wlaczone)
		{
			podstan_gry = 0x12;
			return;
		}
		podstan_gry++;
		return;
	}
	if (numer_rundy & 2)				// Second bonus formation.
	{
		u8 a = (u8)(numer_rundy >> 1);
		u8 b;
		if (a >= 7)
		{
			a = 8;
			b = 3;
		}
		else
		{
			b = (u8)((a >> 1) & 3);
			a = (u8)(b + 5);
		}
		bonus2_liczba_wilkow = a;
		u16 f = SLOWOK(70EB, (u8)(2 * b));
		u8 h = (u8)(f >> 8), l = (u8)(f & 0xFF), c = 0;
		for (u8 k = 0; k < a; k++)
		{
			xi = (u8)(OB_WILKI + k);
			f_b_ul[xi] = 0x80;
			f_aktywny[xi] = 1;
			f_b[xi] = 4;
			f_a[xi] = h;
			h = (u8)((l & 0x0F) + h);
			u16 s = (u16)((l & 0xF0) + c);
			c = (u8)s;
			f_a_ul[xi] = c;
			if (s > 0xFF)
			{
				f_a[xi]++;
				h++;
			}
			obiekt_ustaw_animacje(T_anim_wilk_bieg_a);
		}
	}
	podstan_gry = 0x0F;
}

// $18AF  Substate 4
void podstan04_gra(void)
{
	odczyt_wejscia_gracza();
	if (!tryb_gry)						// Check before switching to bank 3.
		demo_autopilot_mamy();
	mama_krok_klatki();
	przeciwnicy_krok(0);
	wilki_krok_14_obiektow();
	obiekty4_petla();
	obiekty_do_sprajtow();
	zycie_za_punkty();
	test_koniec_fazy();
	kolizje_krok();
	alarm_wilki_na_klifie(0x8C30);			// HL after the collision pass.
	wskaznik_pozostalych_wilkow();
	if (!tryb_gry)
		demo_komunikat_druga_faza();
	ostrzezenie_mruganie();
}

// $18DA  Extra life for points
void zycie_za_punkty(void)
{
	u8 c = prog_zycia_bonus;
	if (c == 0)
	{
		prog_zycia_bonus = dip_bonus_zycia ? 3 : 5;
		return;
	}
	if (MEM(gracz_biezacy ? 0x88A7 : 0x88A4) != c)
		return;
	if (zycia_gracza < 0xFF)
		zycia_gracza++;
	prog_zycia_bonus = daa_dodaj(c, dip_bonus_zycia ? 7 : 8);
	zdarz_01_zycia();
	zagraj_efekt_0b();
}

// $191C  End of phase
void test_koniec_fazy(void)
{
	if (wilki_pozostale || ram_8A82)
		return;
	for (u8 k = OB_WILKI; k < OB_WILKI + 6; k++)
		if (f_stan[k] == 3)
			return;
	podstan_gry++;
	u8 nr = numer_rundy;
	u8 a;
	if (!(nr & 1))
	{
		a = (u8)(liczba_swinek_zabranych + (u8)(dip_trudnosc + (u8)(nr >> 1)));
		if (a >= 0x20)
			a = 0x1F;
	}
	else
	{
		a = (u8)(dip_trudnosc + nr);
		if (a >= 0x20)
			a = 0x1F;
	}
	poziom_trudnosci = a;
	mama_sterowanie = 0;
	ram_8905 = 0;
	ram_8906 = 0;
}

// $196E  Wolves on the cliff
void alarm_wilki_na_klifie(u16 hl)
{
	if (ram_8D55)				// $1971  Return from the entire routine if the flag is set.
		return;
	{
		u8 a = wilki_na_klifie;
		if (a >= 5)
		{
			if (a != 5)
			{
				ram_8D55 = a;
				if (!mama_trafiona)
					zagraj_utwor_01();
			}
			else
			{
				hl = 0x8D68;			// The branch at $198e must still select the flag at $8d68.
				if (!bajt_czytaj(hl))
				{
					bajt_pisz(hl, 1);
					bajt_pisz((u16)((hl & 0xFF00) | (u8)(hl + 2)), 1);
					zagraj_utwor_00();
				}
			}
		}
	}
	if (odliczanie_utworu_zakonczone)
		return;
	if (mama_schwytana_stan)
		return;
	if (ram_8D22)
	{
		ram_8D22--;
		return;
	}
	ram_8D22 = 0x20;
	odliczanie_utworu_zakonczone = 1;
	zagraj_utwor_02_03();
}

// $19CA  Flash the warning
void ostrzezenie_mruganie(void)
{
	if (tryb_gry)
		return;
	if (!alarm_klif_zasygnalizowany)
		return;
	if (--ram_8D6A)
		return;
	ram_8D6A = 0x18;
	if (!(MEM(0x8D69) & 1))
	{
		MEM(0x8D69) = 1;
		kolejka_wstaw(6, 0x0F);
	}
	else
	{
		MEM(0x8D69) = 0;
		kolejka_wstaw(6, 0x8F);
	}
}

// $19EE  Substate 5
void podstan05_koniec_fazy(void)
{
	wilki_atak_koordynator();
	faza_logika_klatki();
	wilki_krok_14_obiektow();
	obiekty4_petla();
	runda_koniec_krok();
	obiekty_do_sprajtow();
}

// $1A47  Clear the intermission flag at $8904 and copy the current player block.
static void runda_zapisz_gracza(u8 z_bonusu)
{
	(void)z_bonusu;
	przerywnik_zrobiony = 0;			// Leave the colour byte at $8104 alone.
	kopiuj_ram(gracz_biezacy ? 0x8980 : 0x8940, 0x8900, 0x3F);
	podstan_gry = 0;
}

// $1A01  Substate 6. E equals $a9 plus twice the substate on entry.
void podstan06_koniec_rundy(u8 e)
{
	u8 a = runda_zeruj_stan(e);
	wilki_na_klifie = a;
	drabina_wysokosc = a;
	wilki_pozostale = (numer_rundy >= 2) ? 0x30 : 0x28;
	numer_rundy++;
	if (!(numer_rundy & 1))
	{
		if (!tryb_gry)
		{
			powrot_do_atrakcji();
			return;
		}
		if (!faza_bonusu)
		{
			numer_rundy--;
			faza_bonusu = 1;			// Announce a bonus after every second round.
			wilki_pozostale = 1;
			wilki_atak_chwyt = 0x40;
		}
		else
		{
			wypelnij_bajtami(0, 0x10, 0x8F45);	// $1A3E  Clear $8f45 through $8f54.
			runda_zapisz_gracza(1);
			return;
		}
	}
	runda_zapisz_gracza(0);
}

// $1A64  Substate 7
void podstan07_utrata_zycia(u8 e)
{
	if (faza_bonusu)
	{
		podstan06_koniec_rundy(e);
		return;
	}
	zagraj_stop82_stop95();
	runda_zeruj_stan(e);
	ram_89E3 = 0;
	if (!tryb_gry)
	{
		powrot_do_atrakcji();
		return;
	}
	if (zycia_gracza)
	{
		zycia_gracza--;
		if (zycia_gracza)
		{
			zdarz_01_zycia();
			podstan_gry = gracz_biezacy ? 11 : 10;	// Switch players.
			return;
		}
	}
	zagraj_utwor_05();
	podstan_gry = (u8)(podstan_gry + (gracz_biezacy ? 2 : 1));	// Game over for player 1 or 2.
	miejsce_w_tabeli = 0;
	skala_wilki_pokazane = 0;
	drabina_wskaznik_videoram = 0;
	wpisz_wynik_do_tabeli();
}

// $1AB2  Insert a score into the rankings
void wpisz_wynik_do_tabeli(void)
{
	u8 c = 30;					// Ten three-byte entries.
	u8 k = 0;					// Entry index in L.
	u16 ix = gracz_biezacy & 1 ? 0x88A5 : 0x88A2;
	u16 iy = 0x8A00;
	for (;;)
	{
		u8 mniejszy;				// The score is below this entry.
		if (MEM(ix + 2) != MEM(iy + 2))
			mniejszy = MEM(ix + 2) < MEM(iy + 2);
		else if (MEM(ix + 1) != MEM(iy + 1))
			mniejszy = MEM(ix + 1) < MEM(iy + 1);
		else
			mniejszy = MEM(ix) < MEM(iy);
		if (!mniejszy)
			break;
		iy += 3;
		k++;
		c -= 3;
		if (c == 0)
			return;
	}
	miejsce_w_tabeli = (u8)(k + 1);
	for (u8 j = 0; j < c; j++)			// Shift the lower scores down one place, copying backwards.
		MEM(0x8A20 - j) = MEM(0x8A1D - j);
	MEM(iy) = MEM(ix);
	MEM(iy + 1) = MEM(ix + 1);
	MEM(iy + 2) = MEM(ix + 2);
	u16 cz = 0x8A30;				// Playing time.
	u16 flaga = 0x89E1;
	if (gracz_biezacy)
	{
		cz = 0x8A33;
		flaga = 0x89E2;
	}
	MEM(flaga) = 1;
	for (u8 j = 0; j < c; j++)			// Move the times with the scores.
		MEM(0x89E0 - j) = MEM(0x89DD - j);
	u16 de = (u16)(0x89E0 - c);
	MEM(de) = MEM(cz + 2);
	MEM(de - 1) = MEM(cz + 1);
	for (u8 j = 0; j < c; j++)			// Move the initials as well.
		MEM(0x8E1F - j) = MEM(0x8E1C - j);
	wypelnij_bajtami(0x10, 3, (u16)(0x8E1E - c));
}

// $1B43  Substate 8
void podstan08_game_over_p1(void)
{
	if (!zeruj_i_wymaz_krok())
		return;
	wymaz_ekran_start();
	ustaw_kolory_kolumn(T_kolory_ekran_game_over);
	kolejka_wstaw(6, 0);				// GAME OVER
	kolejka_wstaw(6, 2);
	czas_gry_pokaz();
	podstan_gry = 0x0C;
	licznik_podstanu = 0;
}

// $1B8C  Substate 9
void podstan09_game_over_p2(void)
{
	if (!zeruj_i_wymaz_krok())
		return;
	ustaw_kolory_kolumn(T_kolory_ekran_game_over);
	kolejka_wstaw(6, 0);
	kolejka_wstaw(6, 3);
	czas_gry_pokaz();
	podstan_gry = 0x0C;
	licznik_podstanu = 0x60;
}

// $1BAB  Substate 10
void podstan10_zmiana_na_p2(void)
{
	if (tryb_dwoch_graczy && ram_8988)
		gracz_biezacy = 1;
	kopiuj_ram(0x8940, 0x8900, 0x3F);
	podstan_gry = 0;
}

// $1BCC  Substate 11
void podstan11_zmiana_na_p1(void)
{
	if (ram_8948)
		gracz_biezacy = 0;
	kopiuj_ram(0x8980, 0x8900, 0x3F);
	podstan_gry = 0;
}

// $1C03  Substate 12
void podstan12_tabela_po_game_over(void)
{
	if (--licznik_podstanu)
		return;
	rysuj_tekst(0x82);
	rysuj_tekst(0x80);
	rysuj_tekst(0x89);
	ustaw_kolory_kolumn(T_kolory_ranking_wynikow);
	zdarz_02_tabela_wynikow();
	kolejka_wstaw(6, 0x11);
	podstan_gry = 0x0E;
#ifndef HOST
	zaslona = 1;					// Draw the entire table in one pass.
#endif
	u8 m = miejsce_w_tabeli;
	if (!m)
		return;
	pisz16(0x89FD, (u16)(0x8000 | (u8)(0x45 + 2 * m)));	// Colour RAM + $45. Advance two cells per entry.
	zagraj_utwor_17();
	MEM(0x89FF) = 7;
}

// $1C53  Substate 13
void podstan13_przerywnik(void)
{
	if (numer_rundy & 1)
		przerywnik_b_krok();
	else
		przerywnik_a_krok();
	obiekty_do_sprajtow();
}

// $1C66  Substate 14
void podstan14_odliczanie_i_inicjaly(void)
{
	u8 l = (u8)(licznik_podstanu - 1);
	licznik_podstanu = l;
	if (inicjaly_gotowe && l == 0)
	{
		po_tabeli_przelacz_gracza();
		return;
	}
	wpisz_inicjaly();
	if (!miejsce_w_tabeli)
		return;
	if (licznik_podstanu & 7)
		return;
	u8 a = MEM(0x89FF);
	u16 hl = MEM16(0x89FD);
	for (u8 b = 0; b < 0x1C; b++)
	{
		MEM(hl) = a;
		hl += 0x20;
	}
	a++;
	if (a >= 0x10)
		a = 6;
	MEM(0x89FF) = a;
}

// $1C9C  Switch players after the rankings
static void po_tabeli_przelacz_gracza(void)
{
	u16 hl = 0x855F;
	for (u8 b = 0; b < 8; b++)
	{
		MEM(hl) = 0x10;
		hl -= 0x20;
	}
	inicjaly_gotowe = 0;
	if (!tryb_dwoch_graczy)
	{
		koniec_gry_obu_graczy();
		return;
	}
	if (gracz_biezacy)
	{
		if (!ram_8948)
		{
			koniec_gry_obu_graczy();
			return;
		}
		gracz_biezacy = 0;
		podstan_gry = 0;
		wypelnij_bajtami(0, 0x3F, 0x8980);
		odwroc_ekran_flaga = 1;
		wymaz_ekran_start();
		rysuj_2up();
	}
	else
	{
		if (!ram_8988)
		{
			koniec_gry_obu_graczy();
			return;
		}
		podstan_gry = 0;
		wypelnij_bajtami(0, 0x3F, 0x8940);
		gracz_biezacy = 1;
		wymaz_ekran_start();
		rysuj_1up();
	}
}

// $1CE7  Draw 2UP or 1UP ($1d0d).
static void napis_up(u16 hl, u8 cyfra)		// The digit is at HL. Place U and P above it in steps of $20.
{
	MEM(hl) = cyfra;
	MEM(hl - 0x20) = 0x25;
	MEM(hl - 0x40) = 0x20;
}

void rysuj_2up(void)
{
	napis_up(0x84E0, 0x02);				// Video RAM + $0e0.
}

void rysuj_1up(void)
{
	napis_up(0x8740, 0x01);				// Video RAM + $340.
}

// $1D15  Both players out of lives
static void koniec_gry_obu_graczy(void)
{
	wypelnij_bajtami(0, 0xBF, 0x8900);		// 191 bytes from $8900.
	if (tryb_dwoch_graczy)
		rysuj_2up();
	else
		rysuj_1up();
	if (kredyty == 0)
	{
		powrot_do_atrakcji();
		return;
	}
	tryb_gry = 0;
	podstan_gry = 0;
	odwroc_ekran_flaga = 1;
	stan_gry = 2;
}

// $1D3C  Return to attract mode
static void powrot_do_atrakcji(void)
{
	tryb_gry = 0;
	podstan_gry = 0;
	gracz_biezacy = 0;
	tryb_dwoch_graczy = 0;
	atrakcja_podstan = 0;
	stan_gry = 1;
	odwroc_ekran_flaga = 1;
	mieso_wlaczone = 1;
	zeruj_sprajty_i_obiekty();
	dzwiek_wycisz_wszystko();
}

// $1D6E  Substate 16
void podstan16_zapowiedz_bonusu(void)
{
	u8 a = wilki_atak_chwyt;
	wilki_atak_chwyt = (u8)(a - 1);
	if (a == 0x40)
	{
		kolejka_wstaw(6, 0x26);			// BONUS STAGE
		zagraj_efekt_13();
		return;
	}
	if (a)
		return;
	podstan_gry = 0;
	faza_bonusu = 2;
	opoznienie_wypuszczania = 0x40;
	if (!(numer_rundy & 2))
		bonus_stage_flaga = 1;
}

// $1D9C  Substate 15
void podstan15_bonus(void)
{
	if (!(numer_rundy & 2))
		bonus1_automat();
	else
		bonus2_automat();
}

// $1DD3  Start of round message
void komunikat_poczatku_rundy(void)
{
	u8 konami = 0;
	if (!przerywnik_zrobiony && tryb_gry && ((numer_rundy & 1) || numer_rundy == 0) && !faza_bonusu)
		konami = 1;
	if (konami)
	{
		ustaw_kolory_kolumn(T_kolory_konami);
		u16 hl = 0x811C;			// Colour RAM + $11c.
		for (u8 b = 0; b < 0x10; b++)
		{
			MEM(hl) = 9;
			hl += 0x20;
		}
		return;
	}
	ustaw_kolory_kolumn((numer_rundy & 1) ? T_kolory_komunikat_rundy_nieparzystej : T_kolory_komunikat_rundy_parzystej);
	u16 hl = 0x8045;				// Four rows at colour RAM + $045 and + $046.
	for (u8 b = 0; b < 4; b++)
	{
		MEM(hl) = 0x0F;
		MEM(hl + 1) = 0x0F;
		hl += 0x20;
	}
}

// $1E55  Read the current player's controls
void odczyt_wejscia_gracza(void)
{
	u8 blokada = (u8)(zabezp_niezgodnosc_ekranu_atrakcji | zabezp_atrakcja_suma_zla);	// $89E5 | $89FB
	if (!blokada)
	{
		if (!tryb_gry)
			return;
		if (!f_stan[0] && !(mama_schwytana_stan | ram_8F57))
		{
			u8 s = (u8)~sprzet_wejscie(odwroc_ekran_flaga ? 1 : 2);
			mama_sterowanie = s;
			u8 h = (u8)((strzal_historia_przycisku << 1) | ((s >> 4) & 1));	// Shift the Fire bit into the button history.
			strzal_historia_przycisku = h;
			if ((h & 7) != 1)
				mama_sterowanie = (u8)(s & ~0x10);
			return;
		}
	}
	mama_sterowanie = 0;
}

// $1EAD  Draw the round heading
void rysuj_naglowek_rundy(void)
{
	if (!zabezp_blokada_zgonu_mamy)
	{
		u16 hl = 0x855F;			// Write ROUND at video RAM + $15f. Character $10 ends the record.
		const u8 *p = ROMW(0x1EA7);
		u8 k = 0;
		u8 a;
		do
		{
			a = p[k++];
			MEM(hl) = a;
			hl -= 0x20;
		} while (a != 0x10);
		u8 bcd = bcd_z_licznika((u8)(numer_rundy + 1));
		u8 d = (u8)(bcd >> 4);
		MEM(0x849F) = d ? d : 0x10;
		MEM(0x847F) = (u8)(bcd & 0x0F);
		u16 de = SLOWOK(200D, (u8)(2 * (d & 1)));	// Round flag pattern.
		kafle_rysuj_3x3(de, 0x8462);
		kopiuj_blok_3x4((u16)(de + 9), 0x8722);
		MEM(0x8483) = (u8)(bcd & 0x0F);
		rysuj_flage_kolor(bcd);
	}
	wskaznik_wilkow_wariant();
	licznik_wilkow_rysuj();
}

// $1FFB  Colour the flag
void rysuj_flage_kolor(u8 b)
{
	kafle_rysuj_3x3((b & 0x20) ? 0x2050 : 0x203B, 0x8062);
}

// $1F8C  Copy four rows of three bytes from DE to HL. The row stride is $20 and HL advances by
// $80.
u16 kopiuj_blok_3x4(u16 de, u16 hl)
{
	const u8 *p = ROMW(de);
	for (u8 w = 0; w < 4; w++)
	{
		u8 l = (u8)hl;
		u16 h = (u16)(hl & 0xFF00);
		for (u8 i = 0; i < 3; i++)
		{
			MEM(h | l) = p[3 * w + i];
			l++;
		}
		hl = (u16)(h | l) + 0x1D;
	}
	return hl;
}

// $1F18  Both wolf counters share the code at $1f4e. Index zero selects the round number.
static void wskaznik_wilkow_rysuj(u8 c)
{
	if (c == 0)
	{
		u8 a = bcd_z_licznika((u8)(numer_rundy + 1));
		u16 de = (a & 0x10) ? 0x1FE6 : 0x1FDA;
		u16 hl = kopiuj_blok_3x4(de, 0x8722);
		wypelnij_bajtami(0x10, 3, hl);
		MEM(0x8743) = wilki_pozostale;
	}
	u16 de = SLOWOK(1FA3, (u8)(2 * c));
	kopiuj_blok_3x4(de, 0x8322);			// Colour RAM + $322.
}

void wskaznik_wilkow_wariant(void)
{
	for (u8 k = 0; k < 7; k++)
		if (MEM(0x89E7 + k) | MEM(0x89E8 + k))
			return;
	wskaznik_wilkow_rysuj((u8)(wilki_pozostale / 10));
}

void wskaznik_pozostalych_wilkow(void)
{
	if (ram_8D56)
		return;
	u8 c = 0;
	u8 a = wilki_pozostale;
	if (a < 0x0A)
		ram_8D56 = 1;
	else
	{
		const u8 *p = ROMW(0x1F87);		// Thresholds of 9, 20, 30, 40 and 48.
		u8 k;
		for (k = 0; k < 5; k++)
			if (p[k] == a)
				break;
		if (k == 5)
			return;
		c = k;
	}
	wskaznik_wilkow_rysuj(c);
}

// $2065  Draw the lives
void rysuj_zycia(void)
{
	u16 hl = 0x863F;
	u8 a = zycia_gracza;
	if (!a)
		return;
	a--;
	u8 c = a;
	if (a)
	{
		if (a >= 5)
			a = 5;
		c = a;
		for (u8 b = 0; b < a; b++)
		{
			MEM(hl) = 0xB0;
			hl -= 0x20;
		}
	}
	a = (u8)(5 - c);
	for (u8 b = 0; b < a; b++)
	{
		MEM(hl) = 0x10;
		hl -= 0x20;
	}
}

// $159B  Dispatch the current substate.
void stan3_rozgrywka(u8 c)
{
	(void)c;
	czas_gry_licznik();
	u8 idx = (u8)(podstan_gry & 0x1F);
	u8 e = (u8)(0xA9 + 2 * idx);			// RST $28 leaves the low byte of the table entry at $15a8 plus one in E.
	switch (idx)
	{
	case 0: podstan00_start_rundy(); break;
	case 1: podstan01_przygotuj_scene(); break;
	case 2: podstan02_rysuj_scene(); break;
	case 3: podstan03_ustaw_obiekty(); break;
	case 4: podstan04_gra(); break;
	case 5: podstan05_koniec_fazy(); break;
	case 6: podstan06_koniec_rundy(e); break;
	case 7: podstan07_utrata_zycia(e); break;
	case 8: podstan08_game_over_p1(); break;
	case 9: podstan09_game_over_p2(); break;
	case 10: podstan10_zmiana_na_p2(); break;
	case 11: podstan11_zmiana_na_p1(); break;
	case 12: podstan12_tabela_po_game_over(); break;
	case 13: podstan13_przerywnik(); break;
	case 14: podstan14_odliczanie_i_inicjaly(); break;
	case 15: podstan15_bonus(); break;
	case 16: podstan16_zapowiedz_bonusu(); break;
	case 17: podstan17_komunikat_koniec(); break;
	case 18: podstan18_demo_punktacja(); break;
	default: break;
	}
	stan3_po_podstanie(e);
}
