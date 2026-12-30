// Convert joystick and keyboard input to the active-low arcade port layout.
#include <c64/cia.h>
#include "wejscie.h"
#include "../logic/pamiec.h"		// Game mode at $8806.

#define DSW0_FREE_PLAY	0xF0		// The low nibble selects free play.
#define DSW1_DOMYSLNE	0x7B		// Three lives in an upright cabinet.

static u8 we_in0 = 0xFF, we_in1 = 0xFF;	// Latched port values.
static u8 we_start_uzbrojony;		// Arm Start after Fire is released in attract mode.

void wejscie_init(void)
{
	cia1.ddra = 0xFF;		// Select keyboard columns. Joystick 2 shares these pins.
	cia1.ddrb = 0x00;		// Keyboard rows and joystick 1.
	cia1.pra = 0xFF;
	we_in0 = 0xFF;
	we_in1 = 0xFF;
	we_start_uzbrojony = 0;
}

void wejscie_klatka(void)
{
	u8 joy, k, in1 = 0xFF, in0 = 0xFF, fire = 0, start = 0;

	cia1.pra = 0xFF;		// No column selected.
	joy = cia1.pra;			// Joystick 2. Bits 0, 1 and 4 are Up, Down and Fire.
	if (!(joy & 0x01))
		in1 &= ~0x04;		// Up.
	if (!(joy & 0x02))
		in1 &= ~0x08;		// Down.
	if (!(joy & 0x10))
		fire = 1;
	if ((joy & 0x1F) == 0x1F && cia1.prb == 0xFF)	// Scan the matrix only when both joysticks are idle.
	{
		cia1.pra = 0xFD;	// Column 1, W on row 1 and S on row 5.
		k = cia1.prb;
		if (!(k & 0x02))
			in1 &= ~0x04;
		if (!(k & 0x20))
			in1 &= ~0x08;
		cia1.pra = 0x7F;	// Column 7, Space on row 4.
		k = cia1.prb;
		if (!(k & 0x10))
			fire = 1;
		cia1.pra = 0xFE;	// Column 0, F1 on row 4.
		k = cia1.prb;
		if (!(k & 0x10))
			start = 1;
		cia1.pra = 0xFF;
	}
	if (fire)
		in1 &= ~0x10;		// IN1 bit 4 fires.
	if (tryb_gry != 0)
		we_start_uzbrojony = 0;	// Holding Fire at game over must not start another game.
	else if (!fire)
		we_start_uzbrojony = 1;	// Wait for a new press.
	else if (we_start_uzbrojony)
		start = 1;
	if (start)
		in0 &= ~0x08;		// IN0 bit 3 starts a game.
	we_in0 = in0;
	we_in1 = in1;
}

u8 wejscie_port(u8 nr)
{
	if (nr == 0)
		return we_in0;
	if (nr == 1)
		return we_in1;
	if (nr == 3)
		return DSW0_FREE_PLAY;
	if (nr == 4)
		return DSW1_DOMYSLNE;
	return 0xFF;			// IN2 stays idle.
}
