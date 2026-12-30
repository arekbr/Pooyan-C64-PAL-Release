// Enter three initials at $7e94 and check for a new game at $7fd6.
// ROM $7E6D-$7FFF
#include "pamiec.h"
#include "procedury.h"

#define ZAPISZ16(a, v)	{ u16 v16_ = (v); MEM(a) = (u8)v16_; MEM((a) + 1) = (u8)(v16_ >> 8); }

static void wpisz_inicjaly_koniec(void)		// $7FA8  Silence the sound, fill unused letters with spaces and start the delay.
{
	dzwiek_wycisz_wszystko();
	u8 b = inicjaly_pozostalo;
	if (b != 0)
	{
		u16 ekran = MEM16(A_inicjaly_pozycja_ekranu);
		u16 zapis = MEM16(A_inicjaly_wskaznik_zapisu);
		do
		{
			*ZAPIS(ekran) = 0x10;
			*ZAPIS(zapis) = 0x10;
			ekran -= 0x20;
			zapis++;
		}
		while (--b);
	}
	licznik_podstanu = 0x80;
	inicjaly_stan = 0;
	inicjaly_gotowe = 1;
}

static void wpisz_inicjaly_stan0_start(void)	// $7EB2  Initialise the screen and table positions, input port and letter A.
{
	ZAPISZ16(A_inicjaly_pozycja_ekranu, A_videoram + 0x165);
	inicjaly_pozostalo = 3;
	u8 miejsce = miejsce_w_tabeli;
	ZAPISZ16(A_inicjaly_limit_czasu, 0x03A0);		// Time allowed for the whole entry.
	ZAPISZ16(A_inicjaly_wskaznik_zapisu, A_ram_8DFD + 3 * miejsce);
	u16 wejscie = A_wejscie_in1;			// The upright cabinet uses IN1.
	if (dip_obudowa_pionowa == 0 && gracz_biezacy != 0)
		wejscie = A_wejscie_in2;
	ZAPISZ16(A_inicjaly_wejscie_ptr, wejscie);
	u16 de = MEM16(A_inicjaly_pozycja_ekranu) + 2 * miejsce;
	ZAPISZ16(A_inicjaly_pozycja_ekranu, de);
	*ZAPIS(de) = 0x11;				// The character code for A is ASCII minus $30.
	inicjaly_litera = 0x11;
	inicjaly_stan = 1;
	inicjaly_powtarzanie = 0x0C;
}

static void wpisz_inicjaly_stan2_przycisk(void)	// $7F5D  Accept the letter on a fresh Fire press.
{
	u8 a = *ZAPIS(MEM16(A_inicjaly_wejscie_ptr));
	u8 cy = (a >> 4) & 1;				// Four rotates put bit 4 into carry.
	inicjaly_historia_przycisku = (u8)((inicjaly_historia_przycisku << 1) | cy);	// Shift the bit into the button history.
	if ((inicjaly_historia_przycisku & 0x07) != 0x01)	// Low bits 001 indicate a new press.
		return;
	ZAPISZ16(A_inicjaly_limit_czasu, 0x03A0);
	u16 zapis = MEM16(A_inicjaly_wskaznik_zapisu);
	*ZAPIS(zapis) = inicjaly_litera;
	ZAPISZ16(A_inicjaly_wskaznik_zapisu, zapis + 1);
	if (--inicjaly_pozostalo == 0)
	{
		wpisz_inicjaly_koniec();
		return;
	}
	u16 ekran = MEM16(A_inicjaly_pozycja_ekranu);
	*ZAPIS(ekran) = inicjaly_litera;
	ekran -= 0x20;
	ZAPISZ16(A_inicjaly_pozycja_ekranu, ekran);
	*ZAPIS(ekran) = 0x11;
	inicjaly_stan = 1;
	inicjaly_litera = 0x11;
}

static void wpisz_inicjaly_zapisz_znak(void)	// $7F57  Write the letter at the cursor and continue into state 2.
{
	*ZAPIS(MEM16(A_inicjaly_pozycja_ekranu)) = inicjaly_litera;
	wpisz_inicjaly_stan2_przycisk();
}

static void wpisz_inicjaly_stan1_wybor(void)	// $7F0E  Count down the timer and repeat Up or Down every twelve ticks.
{
	u16 limit = MEM16(A_inicjaly_limit_czasu) - 1;
	ZAPISZ16(A_inicjaly_limit_czasu, limit);
	if (limit == 0)
	{
		wpisz_inicjaly_koniec();
		return;
	}
	u8 w = *ZAPIS(MEM16(A_inicjaly_wejscie_ptr));
	if (w & 0x08)				// Previous letter.
	{
		if (--inicjaly_powtarzanie != 0)
			return;
		inicjaly_powtarzanie = 0x0C;
		if (--inicjaly_litera < 0x10)
			inicjaly_litera = 0x2C;
		wpisz_inicjaly_zapisz_znak();
		return;
	}
	if (w & 0x04)				// Next letter.
	{
		if (--inicjaly_powtarzanie != 0)
			return;
		inicjaly_powtarzanie = 0x0C;
		if (++inicjaly_litera >= 0x2D)
			inicjaly_litera = 0x10;
		wpisz_inicjaly_zapisz_znak();
		return;
	}
	wpisz_inicjaly_stan2_przycisk();	// Check Fire with the stick centred.
}

static void wpisz_inicjaly_start_nowej_gry(void)	// $7FD6  Start another game when credit remains and the last life is gone.
{
	if (kredyty == 0)
		return;
	u8 a = 0;
	if (tryb_dwoch_graczy != 0)
		a = zycia_gracza | (gracz_biezacy ? ram_8948 : ram_8988);
	if (a != 0)
		return;
	if ((wejscie_in0 & 0x18) == 0)
		return;
	dzwiek_wycisz_wszystko();
	push_start_przycisk();
}

void wpisz_inicjaly(void)			// $7E94  Handle three initials before checking for another game.
{
	if (inicjaly_gotowe == 0)
	{
		if (miejsce_w_tabeli == 0)
			inicjaly_gotowe = 1;
		else
			switch (inicjaly_stan)
			{
			case 0: wpisz_inicjaly_stan0_start(); break;
			case 1: wpisz_inicjaly_stan1_wybor(); break;
			case 2: wpisz_inicjaly_stan2_przycisk(); break;
			}
	}
	wpisz_inicjaly_start_nowej_gry();
}
