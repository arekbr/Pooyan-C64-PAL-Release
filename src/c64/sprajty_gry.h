// The game has 24 sprite slots. The VIC-II has eight sprites.
// The arcade screen is rotated. Each slot at $8840 + 4*i holds Y, attributes, X and a shape code.
// Arcade Y runs across the C64 screen, so VIC X = Y + 8. Arcade X runs down it. Use spr_lut for
// the rows that fit on screen in each scene.
// The pair (code & $3F, attributes & $CF) selects an image. Hide unused slots and anything
// outside the playfield, including the score panel.
// Sort by screen Y and write $D01C along with the other registers. The raster interrupt reads a
// finished plan, switches plans at line 251 and loads the first eight sprites for the next frame.
// A 16-line picture leaves five blank lines. We can rewrite the registers at Y + 17, but the next
// picture must start at least 21 lines below this one. If nine pictures overlap, try to move one
// before dropping it. Protect the basket.
#ifndef SPRAJTY_GRY_H
#define SPRAJTY_GRY_H

#define SPR_WSKAZNIKI	((char *)0xc3f8)	// sprite pointers at screen base + $3F8
#define SPR_N		24			// arcade sprite slots
extern unsigned char spr_brak_wariantu;		// missing variant, substitute used

extern unsigned char spr_zgubione;		// no free hardware sprite
extern volatile unsigned char rirq_count;	// frame counter at line 251
extern volatile unsigned char spr_front, spr_gotowy;	// on screen and ready ($FF = none)
extern unsigned char spr_praca;			// plan under construction
extern volatile unsigned char spr_brak;		// frames without a new plan
extern unsigned char spr_geo;			// row layout, copied from tlo_geo

void sprajty_init(void);		// registers, images and empty plans
void sprajty_irq_start(void);		// call after sprajty_init with interrupts disabled
void sprajty_klatka(void);		// build the next plan
void sprajty_wydaj(void);		// hand it over when spr_gotowy == $FF

#pragma compile("sprajty_gry.c")
#endif
