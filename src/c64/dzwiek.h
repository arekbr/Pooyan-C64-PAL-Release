// SID command queue and player.
#ifndef DZWIEK_H
#define DZWIEK_H

void dzwiek_init(void);				// Silence and initialise all three voices.
void dzwiek_polecenie(unsigned char p);		// Queue the byte sent to $a100.
#ifdef HOST
#define DZW_PRZERWANIE
#else
#define DZW_PRZERWANIE	__noinline __interrupt	// Preserve the zero-page workspace.
#endif
DZW_PRZERWANIE void dzwiek_klatka(void);	// Advance one frame from the raster interrupt in bank 8.

#pragma compile("dzwiek.c")
#endif
