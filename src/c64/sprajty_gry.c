// Map the game's sprite slots to VIC-II registers. See sprajty_gry.h for the coordinates.
#include <c64/vic.h>
#include "sprajty_gry.h"
#include "ekran.h"
#include "../logic/pamiec.h"
#ifdef BANKI
#include "banki.h"
#endif

#ifdef BANKI
// Read the variant tables directly from bank 4. At startup copy the images to RAM under the
// KERNAL, where the VIC-II can see them.
#pragma code(bkod4)
#pragma data(bdane4)
#include "sprites.h"
#include "geometry.h"
#pragma align(spr_lut, 256)
#define SPR_OBRAZY_RAM	((char *)0xe000)
#define SPR_BAZA	((u8)((0xe000 - 0xc000) >> 6))			// VIC bank starts at $C000
#else
// The standalone test puts the image data in RAM, aligned to a sprite boundary.
// $E000-$FFFA
#pragma data(gora)
#include "sprites.h"
#pragma data(data)
#include "geometry.h"
#pragma align(sprajt_obrazy, 64)

#define SPR_BAZA	((u8)(((unsigned)sprajt_obrazy - 0xc000) >> 6))	// pointer to the first image
#endif
#define SPR_UKRYTY	0xFF
#define BUFOR		0x8840		// 24 four-byte slots
#define SPR_Y_DOL	250		// hide starts at or below this line

u8 spr_brak_wariantu;

#define SPR_WYS		16		// picture height in lines
#define SPR_ODSTEP	21		// minimum distance between starts
#define SPR_PRZESTAW	(SPR_WYS + 1)	// first line safe to change

u8 spr_zgubione;			// count dropped sprites
u8 spr_geo;				// select the vertical lookup table

// Sprite multiplexer
static u8 mux_y[SPR_N], mux_x[SPR_N], mux_obraz[SPR_N], mux_kolor[SPR_N];
static u8 mux_mc[SPR_N];		// $FF for multicolour
static u8 mux_kod[SPR_N], mux_atr[SPR_N];	// cached image keys
static u8 mux_por[SPR_N];		// keep the previous Y order for insertion sort
static u8 mux_ypos[SPR_N + 1];		// sorted Y values, index 0 is the sentinel
static u8 post_kody[2];			// parade frames drawn as characters, $FF if dirty

// The interrupt reads one of three 32-entry plans. The game can finish the next plan even if it
// takes more than one PAL frame. Bases are 0, 32 and 64.
// The first eight entries set up the top of the screen. Each later entry reuses sprite e & 7.
#define PLAN_N		96
#define PLAN_KONIEC	251		// end-of-frame interrupt
#ifdef BANKI
#pragma data(data)
#pragma code(code)			// the interrupt can run with any cartridge bank selected
#endif
u8 plan_y[PLAN_N], plan_x[PLAN_N], plan_obraz[PLAN_N], plan_kolor[PLAN_N];
u8 plan_mc[PLAN_N];			// $D01C after this entry, entry 7 for the top of the screen
u8 plan_linia[PLAN_N];			// raster lines for entries 8 onwards, ending with PLAN_KONIEC
volatile u8 spr_front, spr_gotowy = 0xff;
u8 spr_praca = 32;
volatile u8 spr_brak;			// frames to catch up
volatile u8 rirq_count;			// PAL frame counter
static __zeropage volatile u8 spr_nr;	// next interrupt entry
#define K8(a, b, c, d, e, f, g, h)	a, b, c, d, e, f, g, h
#define K96(...)	__VA_ARGS__, __VA_ARGS__, __VA_ARGS__, __VA_ARGS__, __VA_ARGS__, __VA_ARGS__, \
			__VA_ARGS__, __VA_ARGS__, __VA_ARGS__, __VA_ARGS__, __VA_ARGS__, __VA_ARGS__
const u8 spr_k[PLAN_N] = { K96(0, 1, 2, 3, 4, 5, 6, 7) };
const u8 spr_k2[PLAN_N] = { K96(0, 2, 4, 6, 8, 10, 12, 14) };

// KERNAL entry $FF48 has saved A, X and Y. Return through $EA81. Check the raster again after
// writing $D012 and acknowledging the IRQ in case we just crossed the target line.
__asm spr_irq
{
	ldx	spr_nr
	lda	plan_linia, x
	cmp	#251
	beq	.koniec
.wpis:
	ldy	spr_k2, x
	lda	plan_y, x
	sta	$d001, y
	lda	plan_x, x
	sta	$d000, y
	ldy	spr_k, x
	lda	plan_obraz, x
	sta	$c3f8, y
	lda	plan_kolor, x
	sta	$d027, y
	lda	plan_mc, x
	sta	$d01c
	inx
	lda	plan_linia, x
	cmp	plan_linia - 1, x
	beq	.wpis			// next entry in this group
	sta	$d012
	tay
	lda	#$01
	sta	$d019
	cpy	$d012
	bcc	.juz
	beq	.juz
	stx	spr_nr
	jmp	$ea81
.juz:
	cpy	#251
	bne	.wpis
.koniec:
	inc	rirq_count
	ldx	spr_gotowy
	bpl	.nowy
	inc	spr_brak
	ldx	spr_front
	jmp	.gora
.nowy:
	stx	spr_front
	lda	#$ff
	sta	spr_gotowy
.gora:
	lda	plan_y + 0, x
	sta	$d001 + 0
	lda	plan_x + 0, x
	sta	$d000 + 0
	lda	plan_obraz + 0, x
	sta	$c3f8 + 0
	lda	plan_kolor + 0, x
	sta	$d027 + 0
	lda	plan_y + 1, x
	sta	$d001 + 2
	lda	plan_x + 1, x
	sta	$d000 + 2
	lda	plan_obraz + 1, x
	sta	$c3f8 + 1
	lda	plan_kolor + 1, x
	sta	$d027 + 1
	lda	plan_y + 2, x
	sta	$d001 + 4
	lda	plan_x + 2, x
	sta	$d000 + 4
	lda	plan_obraz + 2, x
	sta	$c3f8 + 2
	lda	plan_kolor + 2, x
	sta	$d027 + 2
	lda	plan_y + 3, x
	sta	$d001 + 6
	lda	plan_x + 3, x
	sta	$d000 + 6
	lda	plan_obraz + 3, x
	sta	$c3f8 + 3
	lda	plan_kolor + 3, x
	sta	$d027 + 3
	lda	plan_y + 4, x
	sta	$d001 + 8
	lda	plan_x + 4, x
	sta	$d000 + 8
	lda	plan_obraz + 4, x
	sta	$c3f8 + 4
	lda	plan_kolor + 4, x
	sta	$d027 + 4
	lda	plan_y + 5, x
	sta	$d001 + 10
	lda	plan_x + 5, x
	sta	$d000 + 10
	lda	plan_obraz + 5, x
	sta	$c3f8 + 5
	lda	plan_kolor + 5, x
	sta	$d027 + 5
	lda	plan_y + 6, x
	sta	$d001 + 12
	lda	plan_x + 6, x
	sta	$d000 + 12
	lda	plan_obraz + 6, x
	sta	$c3f8 + 6
	lda	plan_kolor + 6, x
	sta	$d027 + 6
	lda	plan_y + 7, x
	sta	$d001 + 14
	lda	plan_x + 7, x
	sta	$d000 + 14
	lda	plan_obraz + 7, x
	sta	$c3f8 + 7
	lda	plan_kolor + 7, x
	sta	$d027 + 7
	lda	plan_mc + 7, x
	sta	$d01c
	lda	plan_linia + 8, x
	sta	$d012
	txa
	ora	#8
	sta	spr_nr
	lda	#$01
	sta	$d019
#ifdef BANKI
	jsr	b_dzwiek_klatka
#endif
	jmp	$ea81
}

// Replace the system interrupt. Call with interrupts disabled.
void sprajty_irq_start(void)
{
	*(void **)0x0314 = spr_irq;
	vic.ctrl1 &= 0x7f;
	vic.raster = PLAN_KONIEC;
	vic.intr_ctrl = 0xff;
	vic.intr_enable = 1;
}

// Offer the finished plan only when spr_gotowy == $FF.
void sprajty_wydaj(void)
{
	u8 w = spr_praca;
	spr_praca = 96 - spr_front - w;		// third buffer, still free if an interrupt fires here
	spr_gotowy = w;
}
#ifdef BANKI
#pragma code(bkod4)
#pragma data(bdane4)
#endif

static void mux_init(void)
{
	for (u8 i = 0; i < SPR_N; i++)
	{
		mux_por[i] = i;
		mux_y[i] = SPR_UKRYTY;
		mux_kod[i] = 0xff;			// force a cache miss on the first frame
		mux_atr[i] = 0xff;
	}
	for (u8 e = 0; e < PLAN_N; e++)
	{
		plan_y[e] = SPR_UKRYTY;
		plan_x[e] = 0;
		plan_obraz[e] = SPR_BAZA;
		plan_kolor[e] = 0;
		plan_mc[e] = 0;
		plan_linia[e] = PLAN_KONIEC;
	}
	spr_front = 0;
	spr_gotowy = 0xff;
	spr_praca = 32;
	spr_nr = 8;
	post_kody[0] = 0xff;
}

// Insert an entry that moved above its neighbour since the last frame.
static __noinline void mux_wsun(u8 i)
{
	u8 ri = mux_por[i], rr = mux_y[ri], rj = mux_ypos[i];
	do {
		mux_ypos[i + 1] = rj;
		mux_por[i] = mux_por[i - 1];
		rj = mux_ypos[i - 1];
		i--;
	} while (rr < rj);
	mux_por[i] = ri;
	mux_ypos[i + 1] = rr;
}

static void mux_sortuj(void)
{
	mux_ypos[1] = mux_y[mux_por[0]];
#pragma unroll(full)
	for (u8 i = 1; i < SPR_N; i++)
	{
		u8 rr = mux_y[mux_por[i]];
		if (rr < mux_ypos[i])
			mux_wsun(i);
		else
			mux_ypos[i + 1] = rr;
	}
}

// Entry e reuses the sprite from e - 8. Allow at least 21 lines between starts. Schedule each
// change between kp + 17 and sy - 1. Grouping changes in one IRQ saves about 90 cycles per KERNAL
// round trip.
// Leave 16 lines for a full group of eight.
#define SPR_ZAPAS	16
static const u8 spr_bit[PLAN_N] = { K96(1, 2, 4, 8, 16, 32, 64, 128) };

// A ninth sprite overlaps the previous eight. Try a swap, then a small shift. If neither works,
// vary which sprite we skip. Always keep the column containing the basket (slot 22).
#define SPR_PRZESUN	8
#define SPR_LUZ		3			// extra lines for grouped changes
u8 spr_przesuniete;
static u8 zd_los, zd_e, zd_si, zd_mcm;
static __noinline u8 za_duzo(void)
{
	u8 ri = mux_por[zd_si], sy = mux_ypos[zd_si + 1], e8 = zd_e - 8, v, w, naj = e8, i;
	u8 kosz = mux_x[22], x = mux_x[ri];

	// An earlier substitution can free a sprite before e - 8. Find the first one available.
	// Moving a later sprite into an earlier entry is safe if the colour modes agree.
	w = plan_y[e8];
#pragma unroll(full)
	for (u8 n = 1; n < 8; n++)
	{
		if ((plan_y + n)[e8] < w)
		{
			w = (plan_y + n)[e8];
			naj = e8 + n;
		}
	}
	if (naj != e8 && ((zd_mcm & spr_bit[naj]) != 0) != ((zd_mcm & spr_bit[e8]) != 0))
	{
		naj = e8;				// keep the colour mode
		w = plan_y[e8];
	}
	w += SPR_ODSTEP;			// first possible start
	if (w > sy)
	{
		w += SPR_LUZ;
		// Move down by at most SPR_PRZESUN lines. Bring the following sprites along to keep the
		// changes in order.
		if (x == kosz || (u8)(w - sy) > SPR_PRZESUN || w >= SPR_Y_DOL)
			goto odpada;
		for (i = zd_si + 1; i < SPR_N && mux_ypos[i + 1] < w; i++)
			if (mux_x[mux_por[i]] == kosz)
				goto odpada;
		for (i = zd_si; i < SPR_N && mux_ypos[i + 1] < w; i++)
			mux_ypos[i + 1] = w;
		spr_przesuniete++;
	}
	if (naj != e8)
	{
		v = naj;
		w = plan_y[v]; plan_y[v] = plan_y[e8]; plan_y[e8] = w;
		w = plan_x[v]; plan_x[v] = plan_x[e8]; plan_x[e8] = w;
		w = plan_obraz[v]; plan_obraz[v] = plan_obraz[e8]; plan_obraz[e8] = w;
		w = plan_kolor[v]; plan_kolor[v] = plan_kolor[e8]; plan_kolor[e8] = w;
	}
	return 1;
odpada:
	spr_zgubione++;
	u8 inne = mux_mc[ri] ^ zd_mcm;
	zd_los = zd_los * 5 + 1;
	u8 j = (zd_los >> 4) ^ (rirq_count & 15);	// reduce modulo 9 below
	for (u8 n = 0; n < 9; n++)
	{
		if (j > 8)
			j -= 9;
		if (j == 8)
		{
			if (x != kosz)
				return 0;
		}
		else
		{
			v = e8 + j;
			if (plan_x[v] != kosz)
			{
				u8 bit = inne & spr_bit[v];
				if (bit)			// carry this mode change through entry e - 1
				{
					w = spr_praca + 7;
					if (w < v)
						w = v;
					for (; w != zd_e; w++)
						plan_mc[w] ^= bit;
					zd_mcm ^= bit;
				}
				plan_y[v] = sy;
				plan_x[v] = x;
				plan_obraz[v] = mux_obraz[ri];
				plan_kolor[v] = mux_kolor[ri];
				return 0;
			}
		}
		j++;
	}
	return 0;
}

static void plan_zloz(void)
{
	u8 b = spr_praca, mcm = 0;

#pragma unroll(full)
	for (u8 ui = 0; ui < 8; ui++)
	{
		u8 ri = mux_por[ui];
		(plan_y + ui)[b] = mux_ypos[ui + 1];
		(plan_x + ui)[b] = mux_x[ri];
		(plan_obraz + ui)[b] = mux_obraz[ri];
		(plan_kolor + ui)[b] = mux_kolor[ri];
		if (mux_mc[ri])
			mcm |= 1 << ui;
	}
	(plan_mc + 7)[b] = mcm;

	u8 e = b + 8, gr = 0;			// current IRQ line
#pragma unroll(full)
	for (u8 si = 8; si < SPR_N; si++)
	{
		u8 sy = mux_ypos[si + 1];
		if (sy >= SPR_Y_DOL)
			break;
		u8 kp = (plan_y - 8)[e];		// sorted, so kp <= sy
		if ((u8)(sy - kp) < SPR_ODSTEP)
		{
			zd_e = e;
			zd_si = si;
			zd_mcm = mcm;
			kp = za_duzo() ? (plan_y - 8)[e] : 0xff;
			mcm = zd_mcm;
			sy = mux_ypos[si + 1];
		}
		if (kp != 0xff)
		{
			u8 ri = mux_por[si];
			u8 wolny = kp + SPR_PRZESTAW;	// safe to rewrite
			if (wolny > gr)
			{
				gr = sy - SPR_ZAPAS;
				if (gr < wolny)
					gr = wolny;
			}
			plan_linia[e] = gr;
			plan_y[e] = sy;
			plan_x[e] = mux_x[ri];
			plan_obraz[e] = mux_obraz[ri];
			plan_kolor[e] = mux_kolor[ri];
			mcm ^= (mux_mc[ri] ^ mcm) & spr_bit[e];
			plan_mc[e] = mcm;
			e++;
		}
	}
	plan_linia[e] = PLAN_KONIEC;
}

// Try the exact image first, then the same reflection in another colour, then the first variant
// of this shape. Return $FF if the shape has no image.
static u8 wariant_szukaj(u8 kod, u8 atr)
{
	u8 v = sprajt_kod_start[kod], k = sprajt_kod_start[kod + 1];
	u8 wz = atr & 0xCF, odb = atr & 0xC0, zast, jest = 0;

	if (v == k)
		return 0xFF;
	zast = v;
	for (; v != k; v++)
	{
		u8 t = sprajt_wariant_atr[v];
		if (t == wz)
			return v;
		if (!jest && (t & 0xC0) == odb)
		{
			zast = v;
			jest = 1;
		}
	}
	spr_brak_wariantu++;
	return zast;
}

// Place the basket bottom (23) and bow (0) relative to the top (22). Looking up all three Y
// positions separately would squash the basket wherever the background skips a row.
static void kosz_razem(void)
{
	u8 g = mux_y[22], x = MEM(BUFOR + 4 * 22 + 2), d;
	if (g >= SPR_Y_DOL)
		return;
	if (mux_y[23] < SPR_Y_DOL && (u8)(MEM(BUFOR + 4 * 23 + 2) - x) == 16)
	{
		d = g + 16;
		mux_y[23] = d < SPR_Y_DOL ? d : SPR_UKRYTY;
	}
	d = MEM(BUFOR + 2) - x;
	if (mux_y[0] < SPR_Y_DOL && (u8)(d + 16) < 48)
		mux_y[0] = g + d;
}

// Refresh a slot when its shape or attributes change.
static __noinline void zmiana_obrazu(u8 i, u8 kod, u8 atr)
{
	u8 v;
	mux_kod[i] = kod;
	mux_atr[i] = atr;
	mux_obraz[i] = 0;				// empty slot or missing image
	if (kod | atr)
	{
		v = wariant_szukaj(kod & 0x3F, atr);
		if (v != 0xFF)
		{
			mux_obraz[i] = SPR_BAZA + sprajt_wariant_obraz[v];
			mux_kolor[i] = sprajt_wariant_kolor[v];
			mux_mc[i] = sprajt_wariant_tryb[v] ? 0xff : 0;
		}
	}
}

// Convert arcade Y to VIC X. Zero hides the slot.
#define SX1(v)		(u8)((v) >= 1 && (v) <= 224 ? (v) + 8 : 0)
#define SX8(v)		SX1(v), SX1(v + 1), SX1(v + 2), SX1(v + 3), SX1(v + 4), SX1(v + 5), SX1(v + 6), SX1(v + 7)
#define SX64(v)		SX8(v), SX8(v + 8), SX8(v + 16), SX8(v + 24), SX8(v + 32), SX8(v + 40), SX8(v + 48), SX8(v + 56)
static const u8 spr_x_tab[256] = { SX64(0), SX64(64), SX64(128), SX64(192) };

// Read the slots at fixed addresses. The X table also rejects the inactive value $F8.
static void sloty(const u8 *lut)
{
#pragma unroll(full)
	for (u8 i = 0; i < SPR_N; i++)
	{
		u8 sy = SPR_UKRYTY;
		u8 x = spr_x_tab[MEM(BUFOR + 4 * i)];
		if (x)
		{
			u8 kod = MEM(BUFOR + 4 * i + 3), atr = MEM(BUFOR + 4 * i + 1);
			if (kod != mux_kod[i] || atr != mux_atr[i])
				zmiana_obrazu(i, kod, atr);
			if (mux_obraz[i])
			{
				mux_x[i] = x;
				sy = lut[MEM(BUFOR + 4 * i + 2)];
			}
		}
		mux_y[i] = sy;				// hide below the playfield
	}
}

// The parade puts fourteen objects on one line. While they walk, combine each piglet and balloon
// in one sprite. Once they stop, draw the two large figures as characters and pair the piglets so
// the balloons can fly off separately.
// Keep the last two piglets with their balloons until there is room for the separate images.
#define PARA_NAD	5		// offset of the combined picture
#define B_Y(s)		MEM(BUFOR + 4 * (s))
#define B_ATR(s)	MEM(BUFOR + 4 * (s) + 1)
#define B_X(s)		MEM(BUFOR + 4 * (s) + 2)
#define B_KOD(s)	MEM(BUFOR + 4 * (s) + 3)

// The standing figures share ten characters in rows 17 and 18, columns 2 to 6.
#define POST_WIERSZ	17
#define POST_KOL	2
static u8 post_tlo[80];			// flowers underneath the figures
static u8 post_wz[80];			// finish both figures before copying them to the screen

// Columns 0 to 2 hold the first figure, 3 and 4 the second. Frame codes are $0D and $36.
static void postacie_zloz(u8 f0, u8 f1)
{
	for (u8 l = 0; l < 80; l++)
	{
		u8 kol = l >> 3;
		if (kol >= 5)
			kol -= 5;
		u8 i = (kol < 3 ? f0 : f1) ? l + 80 : l;
		post_wz[l] = (post_tlo[l] & sprajt_post_ma[i]) | sprajt_post_wz[i];
	}
}

// Return true when the characters take over from sprites 4 and 5.
static u8 postacie_stoja(void)
{
	u8 k0 = B_KOD(4), k1 = B_KOD(5), zmiana = 0;
	if (B_Y(4) != 39 || B_Y(5) != 57 || B_X(4) != 160 || B_X(5) != 160 || (k0 != 0x0D && k0 != 0x36) || (k1 != 0x0D && k1 != 0x36))
	{
		post_kody[0] = 0xff;
		return 0;
	}
	char *e = (char *)EKRAN + 40 * POST_WIERSZ + POST_KOL, *ke = (char *)KOLORY + 40 * POST_WIERSZ + POST_KOL;
	u8 n = 0;
	for (u8 w = 0; w < 2; w++)
	{
		for (u8 c = 0; c < 5; c++)
		{
			u8 zn = e[c], kod = ZNAK_POSTACI + n;
			if (zn != kod)				// save the new background under the figure
			{
				const char *src = (const char *)ZNAKI + ((unsigned)zn << 3);
				u8 mc = ke[c] & 8;
				for (u8 l = 0; l < 8; l++)
					post_tlo[(u8)(n << 3) + l] = mc ? src[l] : 0;
				e[c] = kod;
				ke[c] = 8 | VCOL_WHITE;
				zmiana = 1;
			}
			n++;
		}
		e += 40;
		ke += 40;
	}
	if (zmiana || k0 != post_kody[0] || k1 != post_kody[1])
	{
		char *z = (char *)ZNAKI + ((unsigned)ZNAK_POSTACI << 3);
		u8 l;
		postacie_zloz(k0 == 0x36, k1 == 0x36);
		for (l = 0; l < 80; l++)
			z[l] = post_wz[l];
		post_kody[0] = k0;
		post_kody[1] = k1;
	}
	return 1;
}

static void obraz_wlasny(u8 s, u8 obraz)	// Bypass the variant table for this frame only.
{
	mux_obraz[s] = SPR_BAZA + obraz;
	mux_mc[s] = 0xff;
	mux_kod[s] = 0xff;
	mux_atr[s] = 0xff;
}

static u8 swinka_nr(u8 i)			// Piglet frame 0 or 1, or $FF if absent.
{
	u8 si = i << 2, k = TABR(BUFOR + 3, si) & 0x3F;
	if (mux_y[i] >= SPR_Y_DOL || TABR(BUFOR + 1, si) != 0xC0)
		return 0xff;
	return k == 0x03 ? 0 : k == 0x09 ? 1 : 0xff;
}

static u8 balon_nad(u8 i)			// Height of the balloon above piglet i, or $FF if absent.
{
	if (mux_y[i + 6] >= SPR_Y_DOL)
		return 0xff;
	return TABR(BUFOR + 2, (u8)(i << 2)) - TABR(BUFOR + 26, (u8)(i << 2));
}

static void para_zloz(u8 i, u8 nr)		// Put the combined image in the balloon slot.
{
	u8 j = i + 6, n;
	switch (TABR(BUFOR + 27, (u8)(i << 2)) & 0x3F)
	{
	case 0x21: n = 0; break;
	case 0x22: n = 2; break;
	case 0x3C: n = 4; break;
	case 0x3D: n = 6; break;
	case 0x3E: n = 8; break;
	default: return;
	}
	obraz_wlasny(j, sprajt_para[n + nr]);
	mux_y[j] = mux_y[i] - PARA_NAD;
	mux_y[i] = SPR_UKRYTY;
}

static void pochod(void)
{
	u8 i, a, b, blisko = 0;
	if (postacie_stoja())
	{
		mux_y[4] = SPR_UKRYTY;
		mux_y[5] = SPR_UKRYTY;
		for (i = 6; i < 10; i++)
			if (balon_nad(i) < 21)
				blisko++;
		for (i = 6; i < 12; i += 2)
		{
			a = swinka_nr(i);
			b = swinka_nr(i + 1);
			if ((a | b) == 0xff)
				continue;
			if (i == 10 && blisko > 3)
			{
				if (balon_nad(10) < 21)
					para_zloz(10, a);
				if (balon_nad(11) < 21)
					para_zloz(11, b);
				continue;
			}
			obraz_wlasny(i, sprajt_dwie[a * 2 + b]);
			mux_x[i] += 2;				// skip empty column 0
			mux_y[i + 1] = SPR_UKRYTY;
		}
	}
	else
		for (i = 6; i < 12; i++)
		{
			a = swinka_nr(i);
			if (a != 0xff && balon_nad(i) == 8 && TABR(BUFOR, (u8)(i << 2)) == TABR(BUFOR + 24, (u8)(i << 2)))
				para_zloz(i, a);
		}
}

void sprajty_klatka(void)
{
	if (spr_geo == 0)
	{
		sloty(spr_lut);
		kosz_razem();
	}
	else
	{
		sloty(spr_lut + 256);
		pochod();
	}
	mux_sortuj();
	plan_zloz();
}

void sprajty_init(void)
{
#ifdef BANKI
	for (unsigned i = 0; i < sizeof(sprajt_obrazy); i++)	// write through the KERNAL ROM to RAM
		SPR_OBRAZY_RAM[i] = ((const char *)sprajt_obrazy)[i];
#endif
	vic.spr_enable = 0;
	vic.spr_msbx = 0;
	vic.spr_expand_x = 0;
	vic.spr_expand_y = 0;
	vic.spr_priority = 0;
	vic.spr_multi = 0;
	vic.spr_mcolor0 = SPRAJT_D025;
	vic.spr_mcolor1 = SPRAJT_D026;
	for (u8 i = 0; i < 8; i++)
	{
		vic.spr_pos[i].x = 0;
		vic.spr_pos[i].y = SPR_UKRYTY;
		SPR_WSKAZNIKI[i] = SPR_BAZA;
	}
	mux_init();
	vic.spr_enable = 0xFF;
}
