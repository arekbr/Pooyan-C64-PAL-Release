// EasyFlash maps one 16 KiB bank at $8000-$bfff.
// Calls across banks go through RAM. Save the current bank, select the target, call it and
// restore the old bank. tools/banks.py writes the wrappers for logic modules.
// The wrappers for graphics and sound live in banki.c.
// Write the shadow byte before $de00. If the sound IRQ fires in between, it restores the bank the
// interrupted code is about to select.
// Only code running in RAM may change $01. At $37 the CPU can write through the cartridge and
// KERNAL ROMs to the underlying RAM. The VIC-II always sees that RAM.
#ifndef BANKI_H
#define BANKI_H
#include <c64/easyflash.h>

#define BANK_GRA	1	// Inputs, events, player and round logic.
#define BANK_WILKI	2	// Enemies, collisions and first bonus.
#define BANK_ZIMNY	3	// Attract mode, intermissions, second bonus and initials.
#define BANK_SPRAJTY	4	// Sprite scheduler and images.
#define BANK_TLO	5	// Background renderer and credits.
#define BANK_SCENY	6	// Scene setup and cached patterns.
#define BANK_LICZ	7	// Tile conversion.
#define BANK_DZWIEK	8	// SID player. The only bank used by the IRQ.

extern __zeropage volatile unsigned char bank_biezacy;	// Shadow of write-only register $de00.
#define BANK_USTAW(b)	do { bank_biezacy = (b); eflash.bank = (b); } while (0)

__interrupt void b_dzwiek_klatka(void);	// Called by the raster interrupt.
// Resident entry points for the main loop
void b_sprajty_init(void);	// Copy the sprite images into RAM at $e000.
void b_sprajty_klatka(void);
#ifdef JEST_TLO
void b_tlo_init(char scena);	// Install the panel font and clear the screen.
void b_tlo_wszystko(void);
void b_tlo_policz(unsigned char zn, unsigned char k, unsigned char atr);	// Bank 5 calls bank 7 on a cache miss.
void b_tlo_klatka(void);
#endif

#pragma compile("banki.c")
#endif
