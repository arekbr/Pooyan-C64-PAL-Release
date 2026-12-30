// Sample inputs and dispatch the current game state at $8805. The VIC-II driver reads the sprite
// buffer directly.
// ROM $066D-$072C
#include "pamiec.h"
#include "procedury.h"

void nmi_obsluga(void)				// $066D
{
	// The C64 needs no watchdog reset at $a000.
	wejscie_in0_poprz3 = wejscie_in0_poprz2;
	wejscie_in0_poprz2 = wejscie_in0_poprz;
	*ZAPIS(0x8814) = wejscie_in1;
	wejscie_in0_poprz = wejscie_in0;
	wejscie_in2 = (u8)~sprzet_wejscie(2);
	wejscie_in1 = (u8)~sprzet_wejscie(1);
	wejscie_in0 = (u8)~sprzet_wejscie(0);
	licznik_klatek--;
	licznik_klatek2--;
	nmi_monety();
	dzwiek_kolejka_wyslij();
	switch (stan_gry)
	{
	case 0: stan0_high_score(); break;
	case 1: stan1_atrakcja(); break;
	case 2: stan2_push_start(); break;
	case 3: stan3_rozgrywka(0); break;		// State 3 ignores register C.
	case 4: stan4_pusty(); break;
	default: break;				// Only states 0 through 4 have dispatch entries.
	}
	sprzet_zatrzask(7, odwroc_ekran_flaga & 1);	// $A187
}
