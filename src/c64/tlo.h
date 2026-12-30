// Each arcade tile occupies one C64 character. Codes live at arcade addresses $8400-$87FF and
// attributes at $8000-$83FF.
// tlo_init loads the score font, clears the display and selects a starting scene. The two data
// pointers in game RAM identify subsequent scenes.
// Call tlo_klatka after the game logic. It checks part of the tile map and draws queued cells,
// starting with the rope and winch. tlo_bezczynne reports an empty queue after a full pass
// without changes.
// tlo_odswiez requests a complete redraw. tlo_scena returns the current scene number.
// The playfield has 29 rows and the VIC-II shows 25. Count from zero at the top. In play, skip
// rows 11, 15, 19 and 23. In the introduction, skip 0, 24, 25 and 28. Screen column x reads
// arcade row 29 - x.
// The first TLO_HUD_ZN characters hold the score font. Allocate the others as needed.
#ifndef TLO_H
#define TLO_H

#if defined(RAM_OFF) && RAM_OFF != 0x8900
#error "TLO_RAM_OFF must match RAM_OFF in pamiec.h"
#endif

// Drawing time and scan intervals
#ifndef TLO_LIMIT
#define TLO_LIMIT		12	// draw budget in cached cells
#endif
#ifndef TLO_KOSZT_OGOLNY
#define TLO_KOSZT_OGOLNY	6
#endif
#ifndef TLO_LIMIT_OSZCZ
#define TLO_LIMIT_OSZCZ	3
#endif
#ifndef TLO_CZAS_STOP
#define TLO_CZAS_STOP	143	// stop drawing after this many pairs of raster lines (156 per frame)
#endif
#ifndef TLO_CZAS_SKAN
#define TLO_CZAS_SKAN	95	// allow extra columns up to this point
#define TLO_Z2_DODATKOWE	8	// maximum extra columns per step
#endif
#ifndef TLO_CZAS_PILNE
#define TLO_CZAS_PILNE	134	// time limit for urgent scans
#endif
#ifndef TLO_KOSZT_GOTOWY
#define TLO_KOSZT_GOTOWY	2	// cost of a new pair with a stored pattern
#endif
#ifndef TLO_Z1_NA_KLATKE
#define TLO_Z1_NA_KLATKE	6	// ranges per scan of the moving tiles
#endif
#ifndef TLO_Z2_NA_KLATKE
#define TLO_Z2_NA_KLATKE	1	// columns per regular playfield scan
#endif

// Keep banked entry points out of line. The caller switches to the bank containing their code and
// tables.
#ifdef HOST
#define TLO_NIE_WKLEJAJ
#else
#define TLO_NIE_WKLEJAJ	__noinline
#endif
TLO_NIE_WKLEJAJ void tlo_init(char scena);
TLO_NIE_WKLEJAJ void tlo_policz(unsigned char zn, unsigned char k, unsigned char atr);	// make a pattern in bank 7
TLO_NIE_WKLEJAJ void tlo_wszystko(void);		// redraw while blanked
void tlo_klatka(void);
extern unsigned char tlo_oszczednie;	// check the rope and winch only, with a smaller budget
char tlo_bezczynne(void);
char tlo_obieg(void);
void tlo_odswiez(void);
char tlo_scena(void);

extern unsigned char tlo_geo;		// row layout shared with the sprites

// Diagnostic counters
extern unsigned tlo_l_brak_puli;	// no free character, retry next scan
extern unsigned tlo_l_kolejka_pelna;	// queue full, retry next scan
extern unsigned tlo_l_hud_nieznany;	// unknown score glyph, show a space
extern unsigned tlo_l_ogolna;		// patterns made from scratch
extern unsigned tlo_l_trafienia;	// cached pairs

#pragma compile("tlo.c")
#endif
