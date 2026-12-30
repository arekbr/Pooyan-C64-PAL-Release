// Wolf icons and the boulder. The scene codes and attributes are in assets/tables.inc.
// ROM $43E1-$50F0
#include "pamiec.h"
#include "procedury.h"

void scena_rysuj_klocki_wilkow(void)	// $4A0B  Only on odd values of the internal round counter.
{
	if (!(numer_rundy & 1))
		return;
	u8 a = wilki_na_klifie;			// $8902  Copy to $8d43 and $8934.
	klif_ikony_licznik = a;
	drabina_wysokosc = a;
	u16 hl;
	if (!a)
	{
		hl = 0x86E3;			// With no wolves only the boulder remains.
		MEM(A_drabina_wskaznik_videoram) = (u8)hl;
		MEM(A_drabina_wskaznik_videoram + 1) = (u8)(hl >> 8);
		hl = (u16)((hl & 0xFF00) | 0x82);
		kafle_rysuj_3x3(T_drabina_czubek_a, hl);	// Boulder pattern at $2754.
		return;
	}
	hl = 0x86A3;
	MEM(A_drabina_wskaznik_videoram) = (u8)hl;
	MEM(A_drabina_wskaznik_videoram + 1) = (u8)(hl >> 8);
	hl = (u16)((hl & 0xFF00) | 0xC3);
	for (u8 b = a; b; b--)			// Draw $da and $db above $d8 and $d9. Move two rows up for each icon.
	{
		*ZAPIS(hl) = 0xDA;
		hl++;
		*ZAPIS(hl) = 0xDB;
		hl += 0xFFDF;
		*ZAPIS(hl) = 0xD8;
		hl++;
		*ZAPIS(hl) = 0xD9;
		hl += 0xFFDF;
	}
	hl += 0xFFBF;
	kafle_rysuj_3x3(T_drabina_czubek_a, hl);
}
