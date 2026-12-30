// Process one of nine commands from the RST $38 queue. The original jump table starts at $0242.
// ROM $020F-$0253
#include "pamiec.h"
#include "procedury.h"

u8 petla_glowna(void)
{
	u8 l = kolejka_odczyt;
	u8 a = *ZAPIS(0x8800 + l);
	u8 e;
	if (a & 0x80)
	{
		bezczynnosc();			// $ff marks a free slot.
		return 0;
	}
	*ZAPIS(0x8800 + l) = 0xFF;
	l++;
	e = *ZAPIS(0x8800 + l);
	*ZAPIS(0x8800 + l) = 0xFF;
	l++;
	if (l < 0xC0)
		l = 0xC0;			// Wrap within $c0 through $ff.
	kolejka_odczyt = l;
	switch (a & 0x0F)
	{
	case 0: zdarz_00_pasek_ikon(); break;
	case 1: zdarz_01_zycia(); break;
	case 2: zdarz_02_tabela_wynikow(); break;
	case 3: zdarz_03_dodaj_punkty(e); break;
	case 4: zdarz_04_zeruj_wynik(e); break;
	case 5: zdarz_05_pokaz_wynik(e); break;
	case 6: rysuj_tekst(e); break;
	case 7: zdarz_07_pokaz_kredyty(); break;
	case 8: zdarz_08_kontrola_sumy(); break;
	default: break;			// Only IDs 0 through 8 have entries.
	}
	return 1;
}
