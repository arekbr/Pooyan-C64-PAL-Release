// The annotations give the arcade address, module, input and output registers.
// xi and yi index object slots. The wy_* variables carry additional results.
#ifndef PROCEDURY_H
#define PROCEDURY_H
#include "pamiec.h"

extern u8 wy_b, wy_c, wy_d, wy_e, wy_z, wy_cy;	// Additional register results.
extern u16 wy_bc, wy_de, wy_hl;

// Hardware interface. The host tests supply their own functions.
u8 sprzet_wejscie(u8 nr);		// Active-low IN0, IN1, IN2, DSW0 and DSW1 in that order.
void sprzet_dzwiek(u8 polecenie);	// Command latch at $a100 and pulse at $a181.
void sprzet_zatrzask(u8 n, u8 bit);	// LS259 bit at $a180 + n.

// m00_start_test_rom
u16 wypelnij_bajtami(u8 a, u8 b, u16 hl);	// $0010 m00 [IN a,b,hl | OUT HL]
u8 odczyt_bajtu_z_tablicy(u8 a, u16 hl);	// $0020 m00 [IN a,hl | OUT A,HL]
void kolejka_wstaw(u8 d, u8 e);	// $0038 m00 [IN d,e | OUT -]

// m01_petla_zdarzen
u8 petla_glowna(void);	// $020F m01 [IN - | OUT -]

// m02_wspolne_ekran_sprajty
void bezczynnosc(void);	// $0254 m02 [IN - | OUT -]
void zeruj_sprajty_i_obiekty(void);	// $02B9 m02 [IN - | OUT -]
u8 zeruj_i_wymaz_krok(void);	// $02C9 m02 [IN - | OUT Z]
u8 wymaz_ekran_krok(u8 b);	// $02CE m02 [IN b | OUT Z]
void wymaz_ekran_start(void);	// $02E3 m02 [IN - | OUT -]
void wymaz_ekran_start_hl(u16 hl);	// $02E6 m02 [IN hl | OUT -]
void obiekty_do_sprajtow(void);	// $02EF m02 [IN - | OUT IX]
void sprajty_korekta_ostatniego_slotu(u16 hl);	// $0320 m02 [IN hl | OUT -]

// m03_polecenia_kolejki
void zdarz_00_pasek_ikon(void);	// $039B m03 [IN - | OUT -]
void zdarz_01_zycia(void);	// $03C2 m03 [IN - | OUT -]
void zdarz_02_tabela_wynikow(void);	// $03E9 m03 [IN - | OUT -]
void zdarz_03_dodaj_punkty(u8 a);	// $0496 m03 [IN a | OUT -]
void zdarz_04_zeruj_wynik(u8 a);	// $0552 m03 [IN a | OUT -]
void zdarz_05_pokaz_wynik(u8 a);	// $056B m03 [IN a | OUT -]
void rysuj_tekst(u8 a);	// $05B2 m03 [IN a | OUT -]
void zdarz_07_pokaz_kredyty(void);	// $05EE m03 [IN - | OUT -]
void zdarz_08_kontrola_sumy(void);	// $0644 m03 [IN - | OUT -]

// m04_nmi
void nmi_obsluga(void);	// $066D m04 [IN - | OUT -]

// m05_stan0_high_score
void stan0_high_score(void);	// $072D m05 [IN - | OUT -]
u8 ustaw_kolory_kolumn(u16 bc);	// $075D m05 [IN bc | OUT A,C,Z,CY]

// m06_stan1_atrakcja
void stan1_atrakcja(void);	// $0899 m06 [IN xi | OUT -]
void atrakcja_0_start(void);	// $08B3 m06 [IN - | OUT -]
void atrakcja_1_wymaz(void);	// $08E9 m06 [IN - | OUT -]
void postacie_krok_i_sprajty(void);	// $09F8 m06 [IN - | OUT IX]
void ramka_animacja_krok(u16 hl);	// $0A28 m06 [IN hl | OUT -]
void stan1_wspolny_koniec(void);	// $0BB5 m06 [IN - | OUT -]
u16 slowo_z_tablicy(u8 a, u16 hl);	// $0C45 m06 [IN a,hl | OUT DE]

// m07_stan2_push_start
void stan2_push_start(void);	// $0C4E m07 [IN - | OUT -]
void push_start_przycisk(void);	// $0D78 m07 [IN - | OUT -]
void start_dwoch_graczy(void);	// $0DA8 m07 [IN - | OUT -]
void start_gry(u16 hl);	// $0DAB m07 [IN hl | OUT -]
void nowa_gra_inicjuj(void);	// $0E00 m07 [IN - | OUT -]

// m08_stan4_kredyty
void stan4_pusty(void);	// $0E53 m08 [IN - | OUT -]
void pokaz_kredyty_lub_free_play(void);	// $0E54 m08 [IN - | OUT -]

// m09_dzwiek_kolejka
void dzwiek_kolejka_wyslij(void);	// $0E64 m09 [IN - | OUT -]
void dzwiek_wyslij_do_cpu(u8 a);	// $0E8F m09 [IN a | OUT -]
u8 dzwiek_kolejka_wstaw_gra(u8 a);	// $0EA2 m09 [IN a | OUT A]
u8 dzwiek_kolejka_wstaw(u8 a);	// $0EB3 m09 [IN a | OUT A]
void dzwiek_wycisz_wszystko(void);	// $0ECF m09 [IN - | OUT -]
void zagraj_efekt_01(void);	// $0ED2 m09 [IN - | OUT -]
void zagraj_efekt_02(void);	// $0ED6 m09 [IN - | OUT -]
void zagraj_stop02_efekt_03(void);	// $0EDA m09 [IN - | OUT -]
void zagraj_efekt_04_warunkowo(void);	// $0EE3 m09 [IN - | OUT -]
void zagraj_efekt_05(void);	// $0EF1 m09 [IN - | OUT -]
void zagraj_efekt_06(void);	// $0EF5 m09 [IN - | OUT -]
void zagraj_efekt_07(void);	// $0EF9 m09 [IN - | OUT -]
void zagraj_efekt_08(void);	// $0EFD m09 [IN - | OUT -]
void zagraj_efekt_09(void);	// $0F01 m09 [IN - | OUT -]
void zagraj_efekt_0a(void);	// $0F05 m09 [IN - | OUT -]
void zagraj_efekt_0b_natychmiast(void);	// $0F09 m09 [IN - | OUT -]
void zagraj_efekt_0b(void);	// $0F0D m09 [IN - | OUT -]
void zagraj_efekt_0c(void);	// $0F11 m09 [IN - | OUT -]
void zagraj_efekt_0d(void);	// $0F15 m09 [IN - | OUT -]
void zagraj_efekt_0e(void);	// $0F19 m09 [IN - | OUT -]
void zagraj_efekt_0f(void);	// $0F1D m09 [IN - | OUT -]
void zagraj_stop15_efekt_10(void);	// $0F21 m09 [IN - | OUT -]
void zagraj_efekt_11(void);	// $0F2B m09 [IN - | OUT -]
void zagraj_stop15_efekt_03_11(void);	// $0F30 m09 [IN - | OUT -]
void zagraj_efekt_12(void);	// $0F3F m09 [IN - | OUT -]
void zagraj_efekt_13(void);	// $0F44 m09 [IN - | OUT -]
void zagraj_efekt_14(void);	// $0F49 m09 [IN - | OUT -]
void zagraj_stop82_stop95(void);	// $0F4E m09 [IN - | OUT -]
void zagraj_utwor_00(void);	// $0F58 m09 [IN - | OUT -]
void zagraj_utwor_01(void);	// $0F6C m09 [IN - | OUT -]
void zagraj_utwor_02_03(void);	// $0F76 m09 [IN - | OUT -]
void zagraj_utwor_04(void);	// $0F88 m09 [IN - | OUT -]
void zagraj_utwor_05(void);	// $0F92 m09 [IN - | OUT -]
void zagraj_utwor_06_09(void);	// $0F97 m09 [IN - | OUT -]
void zagraj_utwor_10_13(void);	// $0FA2 m09 [IN - | OUT -]
void zagraj_utwor_14(void);	// $0FAD m09 [IN - | OUT -]
void zagraj_utwor_15(void);	// $0FB2 m09 [IN - | OUT -]
void zagraj_utwor_16(void);	// $0FBC m09 [IN - | OUT -]
void zagraj_utwor_17(void);	// $0FC1 m09 [IN - | OUT -]

// m10_bonus1_mieso
void bonus1_automat(void);	// $0FD5 m10 [IN xi,yi | OUT -]
u16 rysuj_dwie_cyfry_bcd(u8 a, u16 hl);	// $1119 m10 [IN a,hl | OUT HL,BC,E]
u8 binarne_na_bcd(u8 b);	// $1131 m10 [IN b | OUT A,C]
void wilki_wypuszczanie(void);	// $1171 m10 [IN - | OUT -]

// m11_wilk_automat
void wilk_automat(void);	// $122C m11 [IN xi | OUT -]

// m12_stan3_rozgrywka
u8 bonus_mrugaj_napis(void);	// $1583 m12 [IN - | OUT -]
void stan3_rozgrywka(u8 c);	// $159B m12 [IN c,xi,yi | OUT -]
void podstan00_start_rundy(void);	// $1601 m12 [IN - | OUT -]
void podstan01_przygotuj_scene(void);	// $16B7 m12 [IN - | OUT -]
void podstan02_rysuj_scene(void);	// $175D m12 [IN - | OUT -]
void podstan03_ustaw_obiekty(void);	// $17C1 m12 [IN - | OUT -]
void podstan04_gra(void);	// $18AF m12 [IN - | OUT -]
void zycie_za_punkty(void);	// $18DA m12 [IN - | OUT -]
void test_koniec_fazy(void);	// $191C m12 [IN - | OUT -]
void alarm_wilki_na_klifie(u16 hl);	// $196E m12 [IN hl | OUT -]
void zeruj_obiekty(void);	// $19BC m12 [IN - | OUT -]
void ostrzezenie_mruganie(void);	// $19CA m12 [IN - | OUT -]
void podstan05_koniec_fazy(void);	// $19EE m12 [IN - | OUT -]
void podstan06_koniec_rundy(u8 e);	// $1A01 m12 [IN e | OUT -]
void podstan07_utrata_zycia(u8 e);	// $1A64 m12 [IN e | OUT -]
void wpisz_wynik_do_tabeli(void);	// $1AB2 m12 [IN - | OUT -]
void podstan08_game_over_p1(void);	// $1B43 m12 [IN - | OUT -]
void podstan09_game_over_p2(void);	// $1B8C m12 [IN - | OUT -]
void podstan10_zmiana_na_p2(void);	// $1BAB m12 [IN - | OUT -]
void podstan11_zmiana_na_p1(void);	// $1BCC m12 [IN - | OUT -]
void podstan12_tabela_po_game_over(void);	// $1C03 m12 [IN - | OUT -]
void podstan13_przerywnik(void);	// $1C53 m12 [IN - | OUT -]
void podstan14_odliczanie_i_inicjaly(void);	// $1C66 m12 [IN - | OUT -]
void rysuj_2up(void);	// $1CE7 m12 [IN - | OUT -]
void rysuj_1up(void);	// $1D0D m12 [IN - | OUT -]
void podstan16_zapowiedz_bonusu(void);	// $1D6E m12 [IN - | OUT -]
void podstan15_bonus(void);	// $1D9C m12 [IN - | OUT -]
void komunikat_poczatku_rundy(void);	// $1DD3 m12 [IN - | OUT -]
void odczyt_wejscia_gracza(void);	// $1E55 m12 [IN - | OUT -]
void rysuj_naglowek_rundy(void);	// $1EAD m12 [IN - | OUT -]
void wskaznik_wilkow_wariant(void);	// $1F18 m12 [IN - | OUT -]
void wskaznik_pozostalych_wilkow(void);	// $1F2F m12 [IN - | OUT -]
u16 kopiuj_blok_3x4(u16 de, u16 hl);	// $1F8C m12 [IN de,hl | OUT HL]
void rysuj_flage_kolor(u8 b);	// $1FFB m12 [IN b | OUT -]
void rysuj_zycia(void);	// $2065 m12 [IN - | OUT -]

// m13_mama_winda_pociski
u8 mama_krok_klatki(void);	// $20D4 m13 [IN - | OUT -]
void pociski_krok_klatki(void);	// $2101 m13 [IN - | OUT -]
void strzal_obsluga_przycisku(void);	// $210B m13 [IN - | OUT -]
void pociski_aktualizuj_wszystkie(void);	// $2157 m13 [IN - | OUT -]
void pocisk_krok(void);	// $21CF m13 [IN yi | OUT -]
void mama_animacja_krok(void);	// $22B1 m13 [IN - | OUT IY]
void mama_animacja_czesc(void);	// $22E6 m13 [IN xi | OUT -]
void winda_ruch(void);	// $2329 m13 [IN xi | OUT -]
void kolowrotek_faza_wstecz(void);	// $23A1 m13 [IN - | OUT -]
void mama_synchronizuj_czesci(void);	// $23D7 m13 [IN - | OUT -]
void lina_wydluz_krok(void);	// $2405 m13 [IN - | OUT -]
void mama_ustaw_cztery_sprajty(u16 hl);	// $250F m13 [IN hl,xi | OUT -]
void mama_ustaw_sprajty_petla(u8 b, u16 de, u16 hl);	// $2514 m13 [IN b,de,hl,xi | OUT -]
u8 runda_zeruj_stan(u8 e);	// $2527 m13 [IN e | OUT A]
void scenografia_animuj(void);	// $2563 m13 [IN - | OUT -]
void faza_logika_klatki(void);	// $25A6 m13 [IN - | OUT -]

// m14_mieso_automat
void mieso_automat(void);	// $2778 m14 [IN - | OUT -]

// m15_mama_wyjscie
void runda_koniec_krok(void);	// $28C6 m15 [IN - | OUT -]
void mama_wyjscie_zjazd(void);	// $2901 m15 [IN xi | OUT -]
void mama_wyjscie_bieg_lewo(void);	// $29A0 m15 [IN xi | OUT -]
void mama_wyjscie_zawrot(void);	// $2A01 m15 [IN xi | OUT -]
void mama_wyjscie_bieg_prawo(void);	// $2A32 m15 [IN xi | OUT -]
void mama_wyjscie_kontrola_kodu_podstanu14(void);	// $2A79 m15 [IN xi | OUT -]
void mama_wyjscie_kontrola_kodu_konca_przerywnika(void);	// $2A96 m15 [IN xi | OUT -]
void mama_wyjscie_wybiegniecie(void);	// $2AB3 m15 [IN xi | OUT -]
void mama_wyjscie_koniec(void);	// $2AE8 m15 [IN xi | OUT -]
void pochod_tworz_obiekty(void);	// $2B9A m15 [IN - | OUT -]
u8 pochod_ikony_swinek(u8 a);	// $2BBF m15 [IN a | OUT -]
u8 pochod_tworz_obiekt(void);	// $2BE5 m15 [IN xi | OUT -]
void pochod_aktualizuj_obiekty(void);	// $2C2C m15 [IN - | OUT -]

// m16_pochod_obiekty
u8 pochod_obiekt_krok(void);	// $2C3F m16 [IN xi | OUT -]
u8 pochod_stan11_marsz(void);	// $2C58 m16 [IN xi | OUT -]
void skala_wejscie_fazy_parzystej(void);	// $2D66 m16 [IN - | OUT -]

// m17_skala_wilki
u8 skala_wilki_automat(void);	// $2D78 m17 [IN - | OUT -]
u8 skala_kamienie_aktualizuj(void);	// $2E22 m17 [IN - | OUT -]

// m18_skala_kamienie
void skala_slot_krok(u16 ix);	// $2E36 m18 [IN ix | OUT -]

// m19_wilki_atak
u8 wilki_atak_koordynator(void);	// $308B m19 [IN - | OUT -]
u16 kafle_rysuj_3x3(u16 de, u16 hl);	// $3307 m19 [IN de,hl | OUT HL,DE,C]
u16 kafle_rysuj_2x2(u16 de, u16 hl);	// $3325 m19 [IN de,hl | OUT HL,C]
void wilki_krok_14_obiektow(void);	// $3377 m19 [IN - | OUT -]

// m20_wilki_balony
void wilk_krok_automatu(void);	// $338A m20 [IN xi | OUT -]
void wilk_ruch_w_przod(void);	// $343E m20 [IN xi | OUT -]
void licznik_wilkow_rysuj(void);	// $34C9 m20 [IN - | OUT -]
void wilk_ruch_wstecz(void);	// $34F2 m20 [IN xi | OUT -]
void obiekt_st02_zanik(void);	// $3536 m20 [IN xi | OUT -]
void obiekt_zwolnij(void);	// $3553 m20 [IN xi | OUT -]
void obiekt_ustaw_animacje(u16 de);	// $381E m20 [IN de,xi | OUT -]
void wilk_st04_zlap_balon(void);	// $3865 m20 [IN xi | OUT -]
void wilk_wystrzel_pocisk(void);	// $3A6C m20 [IN xi | OUT -]
void wilk_st06_bieg_po_ziemi(void);	// $3BE3 m20 [IN xi | OUT -]
void wilk_st07_porywa_prosiaka(void);	// $3C92 m20 [IN xi | OUT -]
void wilk_zaczyna_upadek(void);	// $3D99 m20 [IN xi | OUT -]
void obiekt_st11_lot_start(void);	// $3E69 m20 [IN xi | OUT -]
void obiekt_st12_lot(void);	// $3E9C m20 [IN xi | OUT -]
void wilk_st13_spadanie_start(void);	// $3F5C m20 [IN xi | OUT -]
void wilk_st14_spadanie_pauza(void);	// $3F72 m20 [IN xi | OUT -]
void wilk_st15_spadanie(void);	// $3F7C m20 [IN xi | OUT -]
u8 wilk_spadek_o_predkosc(void);	// $3FD5 m20 [IN xi | OUT CY]
void obiekt_st16_suma_rom(void);	// $3FE9 m20 [IN - | OUT -]
void obiekt_krok_animacji(void);	// $4006 m20 [IN xi | OUT -]
void obiekty4_petla(void);	// $40BD m20 [IN - | OUT -]

// m21_obiekty4_scena
void ob4_krok_automatu(void);	// $40D0 m21 [IN xi | OUT -]
void ob4_st00_pauza_start(void);	// $4103 m21 [IN xi | OUT -]
void ob4_st01_lot_do_celu(void);	// $4137 m21 [IN xi | OUT -]
void ob4_st02_zanik(void);	// $416F m21 [IN xi | OUT -]
void ob4_st08_wybuch_start(void);	// $417A m21 [IN xi | OUT -]
void ob4_st09_wybuch_punkty(void);	// $418D m21 [IN xi | OUT -]
void ob4_st11_bieg_i_rzut(void);	// $4221 m21 [IN xi | OUT -]
u8 ob4_wyrzuc_obiekt(void);	// $42DA m21 [IN xi,yi | OUT -]
void ob4_st12_przerwa_po_rzucie(void);	// $4350 m21 [IN xi | OUT -]
void ob4_st13_rzucany_spada(void);	// $4364 m21 [IN xi | OUT -]
void scena_rysuj_wiersz(void);	// $4381 m21 [IN - | OUT -]

// m22_sceny_dane
void scena_rysuj_klocki_wilkow(void);	// $4A0B m22 [IN - | OUT -]

// m23_przeciwnicy_fale
void przeciwnicy_krok(u8 c);	// $511B m23 [IN c | OUT -]
void fala_krok(void);	// $5146 m23 [IN - | OUT -]
void fala_wyzwalacz(void);	// $5150 m23 [IN - | OUT -]
void fala_start_i_zabezp(void);	// $52F6 m23 [IN - | OUT -]
void fala_wypusc_wilka(void);	// $5334 m23 [IN - | OUT -]
u8 fala_wilk_do_slotu(void);	// $5374 m23 [IN xi | OUT -]
void obiekt_c30_jednorazowy(u8 a);	// $53B0 m23 [IN a | OUT -]
void tory_inicjuj_rundy(void);	// $540D m23 [IN - | OUT -]
void tor_inicjuj_obiekt(void);	// $5433 m23 [IN xi | OUT -]
void tor_ustaw_obiekt(u8 b);	// $5489 m23 [IN b,xi | OUT -]
void tor_0b_spawn(void);	// $54C5 m23 [IN - | OUT -]
void tor_0f_spawn(void);	// $5519 m23 [IN - | OUT -]
void tor_13_spawn(void);	// $5564 m23 [IN - | OUT -]
void wilk_wypusc_kolejnego(void);	// $56E8 m23 [IN - | OUT -]
u8 wilk_slot_wolny_inicjuj(u8 c, u8 e);	// $572B m23 [IN c,e,xi | OUT -]
void wilk_wzor_grupy(u8 b);	// $57C3 m23 [IN b,xi | OUT -]

// m24_nmi_monety
void nmi_monety(void);	// $59E8 m24 [IN - | OUT -]
void moneta_service(void);	// $5A06 m24 [IN - | OUT -]
void moneta_2(void);	// $5A1F m24 [IN - | OUT -]
void moneta_1(void);	// $5A56 m24 [IN - | OUT -]
void licznik_monet1_impuls(void);	// $5A9C m24 [IN - | OUT -]

// m25_kolizje_pociskow
void kolizje_krok(void);	// $5AE4 m25 [IN - | OUT -]
void anim_ustaw_obiekt_iy(u16 de);	// $5C75 m25 [IN de,yi | OUT -]
void strzaly_vs_cele(void);	// $6404 m25 [IN - | OUT -]
void przerywnik_a_krok(void);	// $64E2 m25 [IN - | OUT -]

// m26_przerywnik_a_swinki
void przerywnik_a_swinki_automat(void);	// $64FB m26 [IN xi | OUT -]
void przerywnik_a_wilki_krok(void);	// $66C5 m26 [IN xi | OUT -]

// m27_przerywnik_a_wilk
void przerywnik_a_wilk_automat(void);	// $66F1 m27 [IN xi | OUT -]
void przerywnik_koniec(void);	// $67DF m27 [IN xi | OUT -]

// m28_przerywnik_a_oh_boy
void przerywnik_a_oh_boy_automat(void);	// $6822 m28 [IN - | OUT -]

// m29_przerywnik_b
void przerywnik_b_krok(void);	// $68F8 m29 [IN - | OUT -]

// m30_pochod_demo_autopilot
void przerywnik_b_pochod_obiekt(void);	// $6A98 m30 [IN xi | OUT -]
void scenografia_animuj_przerywnik(void);	// $6B13 m30 [IN - | OUT -]
void demo_komunikat_druga_faza(void);	// $6B3B m30 [IN - | OUT -]
void podstan17_komunikat_koniec(void);	// $6BB2 m30 [IN - | OUT -]
void demo_autopilot_mamy(void);	// $6CAB m30 [IN - | OUT -]

// m31_bonus2
void bonus2_automat(void);	// $6DA6 m31 [IN xi,yi | OUT -]

// m32_demo_punktacja
void podstan18_demo_punktacja(void);	// $71B9 m32 [IN - | OUT -]

// m33_demo_cele
void demo_cel_automat(void);	// $72CF m33 [IN xi | OUT -]
void demo_punktacja_nowa_grupa(void);	// $72E1 m33 [IN - | OUT -]
void demo_punktacja_koniec_grupy(void);	// $73E3 m33 [IN - | OUT -]
void demo_punktacja_stan2(void);	// $7421 m33 [IN - | OUT -]

// m34_atrakcja_7_las
void atrakcja_7_las_scena(void);	// $7442 m34 [IN xi | OUT -]
void atrakcja_obiekty_8_krok(void);	// $7625 m34 [IN - | OUT -]

// m35_atrakcja_postac
u8 atrakcja_postac_automat(void);	// $7638 m35 [IN xi | OUT -]
void atrakcja_7_znaki_migaja(void);	// $76AF m35 [IN - | OUT -]
void atrakcja_8_balony(void);	// $76EA m35 [IN - | OUT -]

// m36_atrakcja_balony
void atrakcja_balon_automat(void);	// $7707 m36 [IN xi | OUT -]

// m37_czas_gry_zabezp
void czas_gry_licznik(void);	// $7912 m37 [IN - | OUT -]
void czas_gry_pokaz(void);	// $7960 m37 [IN - | OUT -]

// m39_inicjaly
void wpisz_inicjaly(void);	// $7E94 m39 [IN - | OUT -]

// RST $28 dispatches through a switch at each call site.
#endif
