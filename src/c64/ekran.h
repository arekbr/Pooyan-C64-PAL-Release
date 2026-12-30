// VIC-II bank 3. Columns 0 to 27 hold the playfield. The score panel uses the remaining twelve.
#ifndef EKRAN_H
#define EKRAN_H
#define ZNAK_POSTACI	246	// Character codes 246 through 255 belong to the parade.

#ifdef HOST				// Arrays stand in for C64 video memory on the host.
extern unsigned char host_ekran[1000], host_kolory[1000], host_znaki_a[2048], host_znaki_b[2048], host_rej[3];
#define EKRAN      host_ekran
#define KOLORY     host_kolory
#define ZNAKI      host_znaki_a
#define ZNAKI_B    host_znaki_b
#else
#ifndef EKRAN
#define EKRAN      ((char *)0xc000)
#endif
#ifndef ZNAKI
#define ZNAKI      ((char *)0xc800)
#endif
#ifndef ZNAKI_B
#define ZNAKI_B    ((char *)0xd000)	// RAM under the I/O registers.
#endif
#define KOLORY     ((char *)0xd800)
#define TLO_D018_A 0x02			// $D018  Screen at $c000 and character set at $c800.
#define TLO_D018_B 0x02
#endif
#define POLE_W     28
#define HUD_X      29

#ifndef HOST
void ekran_init(void);				// Multicolour character mode with a black border.

#pragma compile("ekran.c")
#endif
#endif
