// RST services shared by the logic modules.
// ROM $0000-$020E
#include "pamiec.h"
#include "procedury.h"

u16 wypelnij_bajtami(u8 a, u8 b, u16 hl)	// RST $10 fills B bytes at HL with A. Zero means 256. Return the next address.
{
	u16 k = hl + (b ? b : 256);
	if (k <= ADR_OB0 || hl >= ADR_OB_KONIEC)
	{
		u8 *p = ZAPIS(hl);		// Contiguous RAM.
		do
			*p++ = a;
		while (--b);
	}
	else
	{
		do
			bajt_pisz(hl++, a);	// Split any overlapping object records into field arrays.
		while (--b);
	}
	return k;
}

u8 odczyt_bajtu_z_tablicy(u8 a, u16 hl)		// RST $20 returns (HL+A) and leaves its address in wy_hl.
{
	wy_hl = hl + a;
	return bajt_czytaj(wy_hl);
}

void kolejka_wstaw(u8 d, u8 e)			// RST $38 drops the event when bit 7 of the next slot is clear.
{
	u8 l = kolejka_zapis;
	if (*ZAPIS(0x8800 + l) & 0x80)
	{
		*ZAPIS(0x8800 + l) = d;
		l++;
		*ZAPIS(0x8800 + l) = e;
		l++;
		if (l < 0xC0)
			l = 0xC0;
		kolejka_zapis = l;
	}
}
