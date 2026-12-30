// Playing time and the game over display.
// ROM $7912-$7A0C
#include "pamiec.h"
#include "procedury.h"

void czas_gry_licznik(void)			// $7912  Frames, BCD seconds and BCD minutes. The frame limit alternates between $3b and $3c.
{
	u16 hl, de;
	u8 *p, a, lim;
	if (!tryb_gry)
		return;
	if (gracz_biezacy == 0)
	{
		hl = 0x8A30;
		de = 0x89E1;
	}
	else
	{
		hl = 0x8A33;
		de = 0x89E2;
	}
	if (*ZAPIS(de))
		return;				// Stop counting when this player finishes.
	p = ZAPIS(hl);
	lim = (p[1] & 1) ? 0x3C : 0x3B;
	if (p[0] != lim)
	{
		p[0]++;
		return;
	}
	p[0] = 0;
	a = ++p[1];
	if ((a & 0x0F) != 0x0A)
		return;
	a = (a & 0xF0) + 0x10;
	p[1] = a;
	if (a != 0x60)
		return;
	p[1] = 0;
	a = ++p[2];
	if ((a & 0x0F) != 0x0A)
		return;
	p[2] = (a & 0xF0) + 0x10;
}

void czas_gry_pokaz(void)			// $7960  Show YOUR PLAY TIME and the minutes and seconds at video RAM + $22d.
{
	u16 ix = gracz_biezacy == 0 ? 0x8A32 : 0x8A35;
	u16 hl = 0x862D;
	u8 b, c;
	kolejka_wstaw(0x06, 0x09);
	for (b = 2; b; b--)
	{
		c = *ZAPIS(ix);
		*ZAPIS(hl) = c >> 4;
		hl -= 0x20;
		*ZAPIS(hl) = c & 0x0F;
		hl -= 0x20;
		if (!(b & 1))
		{
			*ZAPIS(hl) = 0x51;		// Time separator.
			hl -= 0x20;
			ix--;
		}
	}
	*ZAPIS(ix) = 0;				// Clear three bytes starting at IX. The third is the next player's frame count.
	*ZAPIS(ix + 1) = 0;
	*ZAPIS(ix + 2) = 0;
}
