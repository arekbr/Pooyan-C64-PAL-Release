// The scoring demo drives the basket through a three-state sequence at $71b9.
// ROM $71B9-$72CE
#include "pamiec.h"
#include "procedury.h"

#define demo_slad_licznik	MEM(0x8F3B)		// $8F3B  Arrow tracking timer at $7232.

// State 0
static void demo_autopilot_w_gore(void)		// $71F8  Hold Up.
{
	mama_sterowanie = (mama_sterowanie | 0x04) & ~0x08;
}

static void demo_autopilot_w_dol(void)		// $71E3  Move down to $60 before rising to $59.
{
	if (demo_autopilot_pozycja_a != 0)
	{
		demo_autopilot_w_gore();
		return;
	}
	u8 a = mama_a;
	if (a >= 0x60)
		demo_autopilot_pozycja_a = a;
	mama_sterowanie = (mama_sterowanie & ~0x04) | 0x08;
}

static void demo_autopilot_koniec(void)		// $7292  Clear the controls and hit count before advancing the state.
{
	mama_sterowanie = 0;
	demo_autopilot_pozycja_a = 0;
	demo_punktacja_stan++;
	demo_punktacja_trafione = 0;
}

static u8 demo_strzala_koniec_toru(void)	// $7287  End tracking at projectile coordinate $d0.
{
	u8 a = ram_8C94;
	if (a < 0xD0)
		return a;
	demo_strzala_dolecialo = 1;
	demo_autopilot_koniec();
	return 0;				// XOR A at the end of the routine.
}

static void demo_autopilot_sledz_strzale(void)	// $722A
{
	if (demo_strzala_dolecialo != 0)
	{
		demo_autopilot_koniec();
		return;
	}
	demo_slad_licznik++;
	if ((demo_slad_licznik & 0x07) != 0)
	{
		demo_strzala_koniec_toru();
		return;
	}
	u8 b = (u8)((ram_8C96 >> 3) + 1);
	u16 hl = A_videoram + 0x3E0;		// Track the arrow from video RAM + $3e0 at stride -$20.
	do
		hl -= 0x20;
	while (--b);
	u8 a = demo_strzala_koniec_toru();
	b = (u8)((a >> 3) + 1);
	hl += b;
	*ZAPIS(hl) = 0x2C;			// Character $2c marks the path.
	hl -= 0x400;				// Colour RAM.
	a = ram_8C94;
	if ((ram_8C96 & 0x06) == 0x06)
		*ZAPIS(hl) = ((a & 0x06) == 0x02) ? 0xC0 : 0x80;
	else
		*ZAPIS(hl) = ((a & 0x06) == 0x02) ? 0x40 : 0x00;
}

void demo_autopilot_pozycja(void)		// $71CE  Wait, move to row $59, stop, fire and follow the shot.
{
	if (demo_punktacja_zwloka != 0)
	{
		demo_punktacja_zwloka--;
		return;
	}
	if ((obiekty_pociski_gracza | mama_trzymane_mieso) == 0)	// Neither a shot nor held meat ($71e3).
	{
		demo_autopilot_w_dol();
		return;
	}
	u8 a = mama_a;				// Steer towards the target row at $71fd.
	if (a > 0x59)
	{
		demo_autopilot_w_dol();
		return;
	}
	if (a < 0x59)
	{
		mama_sterowanie = (mama_sterowanie & ~0x04) | 0x08;
		return;
	}
	if (demo_punktacja_trafione == 0)	// Hold position at $720b.
	{
		demo_punktacja_trafione = 1;
		mama_sterowanie &= ~0x0C;
		return;
	}
	if (demo_punktacja_trafione == 2)	// Shoot at $721b.
	{
		demo_autopilot_sledz_strzale();
		return;
	}
	demo_punktacja_trafione = 2;
	mama_sterowanie = 0x10;			// Fire.
}

// States 1 and 2
void demo_punktacja_grupa_krok(void)		// $72A7  Start a group or advance its targets.
{
	if (demo_punktacja_grupa_aktywna == 0)
	{
		demo_punktacja_nowa_grupa();
		return;
	}
	if (demo_punktacja_cele_pozostale == 0)
	{
		demo_punktacja_koniec_grupy();
		return;
	}
	u8 b = (u8)(demo_punktacja_numer_grupy << 1);
	xi = OB_WILKI;
	do
	{
		demo_cel_automat();
		xi++;
	}
	while (--b);
}

void podstan18_demo_punktacja(void)		// $71B9  Each of the three states ends with a sprite update.
{
	switch (demo_punktacja_stan)
	{
	case 0:
		demo_autopilot_pozycja();
		mama_krok_klatki();
		break;
	case 1:
		mama_krok_klatki();
		demo_punktacja_grupa_krok();
		break;
	case 2:
		demo_punktacja_stan2();
		break;
	}
	obiekty_do_sprajtow();
}
