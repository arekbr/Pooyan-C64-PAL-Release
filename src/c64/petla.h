// At raster line 251 the IRQ increments rirq_count and picks up a complete sprite plan. The main
// loop may run one frame ahead. A late frame allows up to three logic steps without drawing.
#ifndef PETLA_H
#define PETLA_H

#define PETLA_MAX_POLECEN	32		// 32 command and argument pairs at $88c0-$88ff.

extern unsigned char petla_spoznienia;		// Eight-bit count of catch-up passes.
unsigned char petla_czas(void);			// Elapsed raster line pairs. A PAL frame has 156.

void petla_start(void);		// Initialise the cartridge and enter the game loop.

#pragma compile("petla.c")
#endif
