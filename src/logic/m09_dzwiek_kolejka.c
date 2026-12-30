// Queue sound effects and music for the SID player.
// ROM $0E64-$0FD4
#include "pamiec.h"
#include "procedury.h"

u8 dzwiek_kolejka_wstaw(u8 a)		// $0EB3  Bypass the demo sound filter and return the new write pointer.
{
	u8 l = dzwiek_kolejka_zapis;
	*ZAPIS(0x8A00 + l) = a;
	if (l == 0x5E)
		l = 0x43;
	else
		l++;
	dzwiek_kolejka_zapis = l;
	return l;
}

u8 dzwiek_kolejka_wstaw_gra(u8 a)	// $0EA2  In demo mode only the bonus phase can queue this sound.
{
	dzwiek_a_zapamietane = a;
	if (!tryb_gry && !faza_bonusu)
		return 0;
	return dzwiek_kolejka_wstaw(a);
}

void dzwiek_wyslij_do_cpu(u8 a)		// $0E8F  Sound latch at $a100 and pulse at $a181.
{
	sprzet_dzwiek(a);
}

void dzwiek_kolejka_wyslij(void)	// $0E64  Send at most one command per tick.
{
	u8 l = dzwiek_kolejka_odczyt;
	u8 b = *ZAPIS(0x8A00 + l);
	if (b == 0xFF)
		return;
	if ((dip_dzwiek_demo & 1) || tryb_gry)
		dzwiek_wyslij_do_cpu(b);
	*ZAPIS(0x8A00 + l) = 0xFF;
	if (l == 0x5E)
		l = 0x43;
	else
		l++;
	dzwiek_kolejka_odczyt = l;
}

static void zagraj_utwor_wspolny(u8 a)	// $0FC3  Select a tune and its three channels ($15 to $17).
{
	dzwiek_kolejka_wstaw_gra(a);
	dzwiek_kolejka_wstaw_gra(0x15);
	dzwiek_kolejka_wstaw_gra(0x16);
	dzwiek_kolejka_wstaw_gra(0x17);
}

void dzwiek_wycisz_wszystko(void)	{ dzwiek_kolejka_wstaw(0x00); }		// $0ECF
void zagraj_efekt_01(void)		{ dzwiek_kolejka_wstaw_gra(0x01); }	// $0ED2
void zagraj_efekt_02(void)		{ dzwiek_kolejka_wstaw(0x02); }		// $0ED6

void zagraj_stop02_efekt_03(void)	// $0EDA
{
	dzwiek_kolejka_wstaw(0x82);
	dzwiek_kolejka_wstaw(0x03);
}

void zagraj_efekt_04_warunkowo(void)	// $0EE3
{
	if (mama_schwytana_stan)
		return;
	if (mama_trafiona)
		return;
	dzwiek_kolejka_wstaw_gra(0x04);
}

void zagraj_efekt_05(void)		{ dzwiek_kolejka_wstaw(0x05); }		// $0EF1
void zagraj_efekt_06(void)		{ dzwiek_kolejka_wstaw_gra(0x06); }	// $0EF5
void zagraj_efekt_07(void)		{ dzwiek_kolejka_wstaw_gra(0x07); }	// $0EF9
void zagraj_efekt_08(void)		{ dzwiek_kolejka_wstaw_gra(0x08); }	// $0EFD
void zagraj_efekt_09(void)		{ dzwiek_kolejka_wstaw(0x09); }		// $0F01
void zagraj_efekt_0a(void)		{ dzwiek_kolejka_wstaw_gra(0x0A); }	// $0F05
void zagraj_efekt_0b_natychmiast(void)	{ dzwiek_wyslij_do_cpu(0x0B); }		// $0F09
void zagraj_efekt_0b(void)		{ dzwiek_kolejka_wstaw_gra(0x0B); }	// $0F0D
void zagraj_efekt_0c(void)		{ dzwiek_kolejka_wstaw_gra(0x0C); }	// $0F11
void zagraj_efekt_0d(void)		{ dzwiek_kolejka_wstaw_gra(0x0D); }	// $0F15
void zagraj_efekt_0e(void)		{ dzwiek_kolejka_wstaw_gra(0x0E); }	// $0F19
void zagraj_efekt_0f(void)		{ dzwiek_kolejka_wstaw_gra(0x0F); }	// $0F1D

void zagraj_stop15_efekt_10(void)	// $0F21
{
	dzwiek_kolejka_wstaw_gra(0x95);
	dzwiek_kolejka_wstaw_gra(0x10);
}

void zagraj_efekt_11(void)		{ dzwiek_kolejka_wstaw_gra(0x11); }	// $0F2B

void zagraj_stop15_efekt_03_11(void)	// $0F30
{
	dzwiek_kolejka_wstaw_gra(0x95);
	dzwiek_kolejka_wstaw_gra(0x03);
	dzwiek_kolejka_wstaw_gra(0x11);
}

void zagraj_efekt_12(void)		{ dzwiek_kolejka_wstaw_gra(0x12); }	// $0F3F
void zagraj_efekt_13(void)		{ dzwiek_kolejka_wstaw_gra(0x13); }	// $0F44
void zagraj_efekt_14(void)		{ dzwiek_kolejka_wstaw_gra(0x14); }	// $0F49

void zagraj_stop82_stop95(void)		// $0F4E
{
	dzwiek_kolejka_wstaw(0x82);
	dzwiek_kolejka_wstaw(0x95);
}

void zagraj_utwor_00(void)		// $0F58
{
	dzwiek_kolejka_wstaw_gra(0x96);
	dzwiek_kolejka_wstaw_gra(0x97);
	dzwiek_kolejka_wstaw(0x18);
	dzwiek_kolejka_wstaw(0x15);
}

void zagraj_utwor_01(void)		// $0F6C
{
	dzwiek_kolejka_wstaw(0x19);
	dzwiek_kolejka_wstaw(0x15);
}

void zagraj_utwor_02_03(void)		// $0F76
{
	if (alarm_klif_zasygnalizowany)
		return;
	// $0F76  Queue the tune only once, then start the channels.
	zagraj_utwor_wspolny((u8)((numer_rundy & 1) + 0x1A));
}

void zagraj_utwor_04(void)		// $0F88
{
	dzwiek_kolejka_wstaw_gra(0x82);
	zagraj_utwor_wspolny(0x1C);
}

void zagraj_utwor_05(void)		{ zagraj_utwor_wspolny(0x1D); }						// $0F92
void zagraj_utwor_06_09(void)		{ zagraj_utwor_wspolny((u8)(((numer_rundy >> 1) & 3) + 0x1E)); }	// $0F97
void zagraj_utwor_10_13(void)		{ zagraj_utwor_wspolny((u8)(((numer_rundy >> 1) & 3) + 0x22)); }	// $0FA2
void zagraj_utwor_14(void)		{ zagraj_utwor_wspolny(0x26); }						// $0FAD

void zagraj_utwor_15(void)		// $0FB2
{
	dzwiek_kolejka_wstaw(0x27);
	dzwiek_kolejka_wstaw(0x15);
}

void zagraj_utwor_16(void)		{ zagraj_utwor_wspolny(0x28); }						// $0FBC
void zagraj_utwor_17(void)		{ zagraj_utwor_wspolny(0x29); }						// $0FC1
