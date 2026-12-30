// The VIC-II draws the 28-column playfield and the 12-column score panel with a single character
// set.
// Each playfield cell holds one arcade tile. Use the row maps in tiles.h to fit the rotated
// picture on the screen.
// Compare the tile map with a shadow copy a few columns at a time. Give the rope and winch
// priority.
// Look up a character by tile code and attributes. If the pair is new, take a free character,
// fill in its eight bytes and record its colour. Count references as cells change.
// Leave unused characters in the hash table until we need their slots again.
// A change of scene selects new colours, row maps and patterns.
// Arcade columns 0, 1 and 31 supply the score panel on the right.
#include "tlo.h"
#include "ekran.h"
// The cartridge puts the frame renderer in bank 5, startup and common patterns in bank 6, and the
// code to build unusual patterns in bank 7. See main.c for the section boundaries.
// All variables in tlo_ram must be set up here. Only the ordinary BSS is cleared at startup.
#ifdef TLO_TEST
#define TLO_DANE			// allow a test to change a tile
#endif
#include "tiles.h"

typedef unsigned char b8;
typedef unsigned short b16;

#ifdef HOST
extern unsigned char pamiec[0x10000];	// arcade address space
unsigned char host_ekran[1000], host_kolory[1000], host_znaki_a[2048], host_znaki_b[2048], host_rej[3];
#define VRAM		(pamiec + 0x8440)	// first visible arcade row
#define CRAM		(pamiec + 0x8040)
#define RAM16(a)	((b16)pamiec[a] | ((b16)pamiec[(a) + 1] << 8))
#define RAM8X(a, x)	(pamiec[(a) + (x)])
#else
#include <c64/vic.h>
#define TLO_RAM_OFF	0x8900			// must match RAM_OFF in pamiec.h
#define VRAM		((b8 *)(b16)(0x8440 + TLO_RAM_OFF))	// $0D40 after wrapping
#define CRAM		((b8 *)(b16)(0x8040 + TLO_RAM_OFF))	// $0940
#define RAM16(a)	(*(b16 *)(b16)((a) + TLO_RAM_OFF))
#define RAM8X(a, x)	(((b8 *)(b16)((a) + TLO_RAM_OFF))[x])
#endif

#define CIEN_N		896			// 28 arcade rows of 32 bytes
#define KOL_P		32			// rope and winch
#define KOL_N		128			// regular queue
#define OBIEG(n, na)	(((n) + (na) - 1) / (na))
#define TLO_WYMUS_NA_KLATKE	4		// ranges per step after a refresh
#define NIC		0			// end of chain, code 0 is the space in the score font
#define GEO_CY		29			// arcade rows
#define GEO_RZAD	25			// C64 rows
#define ATR_MASKA	0xCF			// palette in bits 0 to 3, reflections in bits 6 and 7
#define BEZ_SCENY	0xFF
#define TEKST(k)	((k) < 0x2D ? (k) != 0x10 : ((k) == 0x43 || (k) == 0x47 || (k) == 0x51 || (k) == 0x53))	// text tile codes

// Cleared at startup
unsigned tlo_l_brak_puli, tlo_l_kolejka_pelna, tlo_l_hud_nieznany, tlo_l_ogolna, tlo_l_trafienia;

unsigned char tlo_oszczednie;
unsigned char tlo_geo;			// row layout, also used by sprites

// Background workspace
#ifdef TLO_SEKCJE
#pragma bss(tlo_ram)
#endif
static b8 s_nr, s_t, s_start;
static TLO_DANE b8 *s_cy, *s_rzad;	// row maps in both directions
static TLO_DANE b8 *s_naj;			// local colour and source colour to VIC bits
static b8 kand[16];				// colours available for individual cells
static b16 ost_k, ost_a;			// previous scene pointers
static b8 cien_v[CIEN_N], cien_c[CIEN_N];	// shadow tile map
static b8 wkol[700];				// set while a cell is queued
static b8 qp_cx[KOL_P], qp_cy[KOL_P], qp_g, qp_n;
static b8 qn_cx[KOL_N], qn_cy[KOL_N], qn_g, qn_n;
static b8 kur1, kur2, kurh, z2_pilne, klatka, czyste, zmiana, kurp;
static b8 wym_dyn, wym_pole;			// next ranges due for a forced scan
// Each hash chain links characters with zn_nast and ends at NIC.
static b8 hz[256];
static b8 zn_nast[256], zn_kod[256], zn_atr[256], zn_kol[256], zn_jest[256];
static b8 zn_uz[256], zn_uzh[256];		// number of cells using a character, low and high bytes
static b8 z0_poz_lo[TLO_Z0_KAFLI], z0_poz_hi[TLO_Z0_KAFLI];	// rope and winch screen offsets, high byte $FF for a skipped row
static b16 s_got;				// page offset of the scene's pattern group
#ifdef TLO_SEKCJE
#pragma bss(bss)
#pragma code(tlo_kod)
#endif

#if !defined(HOST) && defined(BANKI)
#include "banki.h"
unsigned char petla_czas(void);			// elapsed pairs of raster lines
#endif
// Try a stored pattern before building one from scratch. This routine runs in RAM so it can
// switch from bank 5 to bank 6 while it reads.
#ifdef TLO_SEKCJE
#pragma code(code)
#endif
#if !defined(HOST)
__noinline
#endif
static b8 gotowy_wzor(b8 zn, b8 k, b8 atr)
{
#ifdef TLO_BEZ_GOTOWYCH
	return 0;
#else
	b8 wynik = 0;
#if !defined(HOST) && defined(BANKI)
	b8 bank = bank_biezacy;
	BANK_USTAW(BANK_SCENY);
#endif
	b16 s = s_got + k;
	b8 hi = tlo_got_hi[s];
	if (hi != 0xff)
	{
		b16 p = ((b16)hi << 8) | tlo_got_lo[s];
		while (tlo_got_kod[p] == k)
		{
			if (tlo_got_atr[p] == atr)
			{
				const b8 *w = tlo_got_wz + (p << 3);
				b8 *dst = (b8 *)ZNAKI + ((b16)zn << 3);
				for (b8 j = 0; j < 8; j++)
					dst[j] = w[j];
				zn_kol[zn] = tlo_got_kol[p];
				wynik = 1;
				break;
			}
			p++;
		}
	}
#if !defined(HOST) && defined(BANKI)
	BANK_USTAW(bank);
#endif
	return wynik;
#endif
}
#ifdef TLO_SEKCJE
#pragma code(tlo_kod)
#endif

static inline b8 hasz(b8 k, b8 a)
{
	return k ^ (b8)(a << 4);
}

// Return the cached character or NIC on a miss.
static inline b8 znajdz(b8 k, b8 a)
{
	b8 c = hz[hasz(k, a)];
	while (c != NIC && (zn_kod[c] != k || zn_atr[c] != a))
		c = zn_nast[c];
	return c;
}

// Write character c at screen offset p and update both reference counts.
static inline void znak_na_ekran(b16 p, b8 c)
{
	b8 stary = EKRAN[p];
	if (stary >= TLO_HUD_ZN)
	{
		if (zn_uz[stary] == 0)
			zn_uzh[stary]--;
		zn_uz[stary]--;
	}
	zn_uz[c]++;
	if (zn_uz[c] == 0)
		zn_uzh[c]++;
	EKRAN[p] = c;
	KOLORY[p] = zn_kol[c];
}

// Queue a screen cell once.
static b8 wstaw(b8 cx, b8 cy, b8 pierwsza)
{
	b16 pos = (((b16)tlo_m28_hi[cy] << 8) | tlo_m28_lo[cy]) + cx;
	if (wkol[pos])
		return 1;
	if (pierwsza && qp_n < KOL_P)
	{
		b8 i = (b8)(qp_g + qp_n) & (KOL_P - 1);
		qp_cx[i] = cx;
		qp_cy[i] = cy;
		qp_n++;
	}
	else if (qn_n < KOL_N)
	{
		b8 i = (b8)(qn_g + qn_n) & (KOL_N - 1);
		qn_cx[i] = cx;
		qn_cy[i] = cy;
		qn_n++;
	}
	else
	{
		tlo_l_kolejka_pelna++;
		return 0;
	}
	wkol[pos] = 1;
	return 1;
}

// Copy a changed tile into the shadow map only after there is space in the queue. A full queue
// leaves the old value in place for the next scan.
// Draw from the shadow map. If a tile changes twice between scans, reading live memory here could
// leave the intermediate image on screen.
static b8 zmiana_kafla(b16 o, b8 cx, b8 k, b8 pierwsza)
{
	zmiana = 1;
	b8 cy = s_cy[k];
	if (cy == 0xff && tlo_geo == 0 && (TEKST(cien_v[o]) || TEKST(RAM8X(0x8440, o))))
		cy = s_cy[k - 1];		// move text on skipped rows up one row
	if (cy != 0xff)
	{
		if (qn_n > KOL_N - 1)
		{
			tlo_l_kolejka_pelna++;
			return 0;
		}
		if (!wstaw(cx, cy, pierwsza))
			return 0;
	}
	cien_v[o] = VRAM[o];
	cien_c[o] = CRAM[o];
	return 1;
}

// The rope and winch can change ten tiles at once. All lie on the first page, so check fixed
// addresses and draw cached pairs immediately.
#if !defined(HOST)
__noinline
#endif
static void zmiana_z0(b8 n)
{
	b8 x = tlo_z0_lo[n];
	b8 k = RAM8X(0x8440, x), a = RAM8X(0x8040, x);
	b8 ph = z0_poz_hi[n];
	zmiana = 1;
	if (ph != 0xff)
	{
		b8 am = a & ATR_MASKA;
		b8 c = znajdz(k, am);
		if (c == NIC)
		{
			zmiana_kafla(x, tlo_z0_cx[n], tlo_z0_k[n], 1);
			return;
		}
		znak_na_ekran(((b16)ph << 8) | z0_poz_lo[n], c);
	}
	cien_v[x] = k;
	cien_c[x] = a;
}

#define TLO_SPR(n, o)	if (VRAM[o] != cien_v[o] || CRAM[o] != cien_c[o]) zmiana_z0(n);
static void skanuj_z0(void)
{
	TLO_Z0_SKAN
}

// A tile at field row k and C64 column cx has offset (27 - cx) * 32 + 2 + k from $8440.
static b8 zmiana_sx(b8 strona, b8 x, b8 pierwsza)
{
	return zmiana_kafla(((b16)strona << 8) | x, 27 - (b8)((b8)(strona << 3) | (x >> 5)), (x & 31) - 2, pierwsza);
}

// Each range fits on one page because arcade rows are 32 bytes long.
// Keep calls outside the inner search loop so the index can stay in a register.
#define TLO_SKAN_STR(s) \
	for (;;) \
	{ \
		do \
		{ \
			x--; \
			if ((VRAM + 256 * s)[x] != (cien_v + 256 * s)[x] || (CRAM + 256 * s)[x] != (cien_c + 256 * s)[x]) \
				goto rozne##s; \
		} while (x != x0); \
		break; \
	rozne##s: \
		zmiana_sx(s, x, 0); \
		if (x == x0) \
			break; \
	}
static void skanuj(b8 n)
{
	b8 x0 = tlo_sp_lo[n];
	b8 x = x0 + tlo_sp_n[n];
	switch (tlo_sp_hi[n])
	{
	case 0: TLO_SKAN_STR(0) break;
	case 1: TLO_SKAN_STR(1) break;
	case 2: TLO_SKAN_STR(2) break;
	default: TLO_SKAN_STR(3) break;
	}
}

// Force a scan of range n. Retry later if the queue fills up.
static b8 wymus(b8 n)
{
	b8 x0 = tlo_sp_lo[n], strona = tlo_sp_hi[n];
	b8 ile = tlo_sp_n[n];
	for (b8 i = 0; i < ile; i++)
	{
		if (!zmiana_sx(strona, x0 + i, n < TLO_Z0))
			return 0;
	}
	return 1;
}

// Translate one score panel cell directly into a glyph and a colour.
static void hud_zmiana(b8 n)
{
	b16 o = ((b16)tlo_hud_off_hi[n] << 8) | tlo_hud_off_lo[n];
	b16 p = ((b16)tlo_hud_poz_hi[n] << 8) | tlo_hud_poz_lo[n];
	b8 a = VRAM[o], b = CRAM[o];
	b8 zn = tlo_hud_znak[a];
	if (zn == 0 && a != 0x10)
		tlo_l_hud_nieznany++;
	cien_v[o] = a;
	cien_c[o] = b;
	EKRAN[p] = zn;
	KOLORY[p] = tlo_hud_kol[b & 15];		// bit 3 clear selects high resolution
	zmiana = 1;
}

// Scan one of six score groups at a time, using fixed addresses.
#if TLO_HUD_GRUP != 6
#error "The HUD scanner expects six groups in tiles.h"
#endif
#define TLO_HSPR(n, o)	if (VRAM[o] != cien_v[o] || CRAM[o] != cien_c[o]) hud_zmiana(n);
static void hud_skanuj(void)
{
	switch (kurh)
	{
	case 0: TLO_HUD_SKAN_0 break;
	case 1: TLO_HUD_SKAN_1 break;
	case 2: TLO_HUD_SKAN_2 break;
	case 3: TLO_HUD_SKAN_3 break;
	case 4: TLO_HUD_SKAN_4 break;
	default: TLO_HUD_SKAN_5 break;
	}
	kurh++;
	if (kurh == TLO_HUD_GRUP)
		kurh = 0;
}

// A row of character pixels comes from one column of the arcade tile. Bit 6 reverses the order of
// the columns.
#define TLO_ZLICZ(n)		pix[(b8)(p + n)] = a; if (kand[a]) { if (licz[a] == 0) kolej[nk++] = a; licz[a]++; }
#define TLO_PIKS(n, m)		{ b8 bb = src[m]; b8 a = kt[bb >> 4]; if (a == t) a = kt[bb & 15]; TLO_ZLICZ(n) }
#define TLO_PIKS_ODB(n, m)	{ b8 bb = src[m]; b8 a = kt[bb & 15]; if (a == t) a = kt[bb >> 4]; TLO_ZLICZ(n) }

// Try high resolution for a tile with just the background and one other colour. If that fails,
// make a multicolour character.
#define TLO_HBIT(v)		{ b8 a = kt[v]; w <<= 1; if (a != t) { if (c == 0xff) c = a; else if (c != a) return 0; w |= 1; } }
// Bank 7 handles tiles missing from the stored patterns.
#ifdef TLO_SEKCJE
#pragma code(tlo_kod_licz)
#endif
static b8 policz_hires(b8 zn, b8 k, b8 atr)
{
	const b8 *sur = tlo_sur + ((b16)k << 5);
	const b8 *kt = tlo_koltab + (b8)((atr & 15) << 4);
	b8 *dst = (b8 *)ZNAKI + ((b16)zn << 3);
	b8 t = s_t, c = 0xff;
	for (b8 x = 0; x < 8; x++)
	{
		b8 xx = x, w = 0;
		if (atr & 0x40)
			xx ^= 7;
		const b8 *src = sur + (b8)(xx << 2);
		if (atr & 0x80)
		{
			for (b8 m = 0; m < 4; m++)
			{
				b8 bb = src[3 - m];
				TLO_HBIT(bb & 15)
				TLO_HBIT(bb >> 4)
			}
		}
		else
		{
			for (b8 m = 0; m < 4; m++)
			{
				b8 bb = src[m];
				TLO_HBIT(bb >> 4)
				TLO_HBIT(bb & 15)
			}
		}
		dst[x] = w;
	}
	if (c == 0xff)
		return 0;
	if (tlo_geo == 1 || (tlo_napis[k >> 3] & (b8)(1 << (k & 7))))
		c = tlo_zamiana[c];
	if (c >= 8 || c == t)
		return 0;
	zn_kol[zn] = c;
	return 1;
}

TLO_NIE_WKLEJAJ void tlo_policz(unsigned char zn, unsigned char k, unsigned char atr)
{
	if (policz_hires(zn, k, atr))
		return;
	b8 pix[32];
	b8 licz[8], kolej[8];
	b8 t = s_t;
	const b8 *sur = tlo_sur + ((b16)k << 5);
	const b8 *kt = tlo_koltab + (b8)((atr & 15) << 4);
	for (b8 j = 0; j < 8; j++)
		licz[j] = 0;
	b8 nk = 0, x = 0, p = 0;
	do
	{
		b8 xx = x;
		if (atr & 0x40)
			xx ^= 7;
		const b8 *src = sur + (b8)(xx << 2);
		if (atr & 0x80)
		{
			TLO_PIKS_ODB(0, 3) TLO_PIKS_ODB(1, 2) TLO_PIKS_ODB(2, 1) TLO_PIKS_ODB(3, 0)
		}
		else
		{
			TLO_PIKS(0, 0) TLO_PIKS(1, 1) TLO_PIKS(2, 2) TLO_PIKS(3, 3)
		}
		x++;
		p += 4;
	} while (p != 32);
	// Pick the most frequent available local colour. Break ties in scan order.
	b8 wl = 8, naj = 0;
	for (b8 j = 0; j < nk; j++)
	{
		b8 c = kolej[j];
		if (licz[c] > naj)
		{
			naj = licz[c];
			wl = c;
		}
	}
	const b8 *bity = s_naj + (b8)(wl << 4);
	b8 *dst = (b8 *)ZNAKI + ((b16)zn << 3);
	p = 0;
	for (b8 l = 0; l < 8; l++)
	{
		b8 w = bity[pix[p]];
		w = (b8)(w << 2) | bity[pix[p + 1]];
		w = (b8)(w << 2) | bity[pix[p + 2]];
		w = (b8)(w << 2) | bity[pix[p + 3]];
		dst[l] = w;
		p += 4;
	}
	zn_kol[zn] = (wl == 8) ? 8 : (8 | wl);
}
#ifdef TLO_SEKCJE
#pragma code(tlo_kod)
#endif
#if !defined(HOST) && defined(BANKI)
#define tlo_policz	b_tlo_policz		// switch to bank 7
#endif

// Take the next unreferenced character in round-robin order. Unlink its old key before assigning
// a new one.
#ifdef TLO_SEKCJE
#pragma code(code)
#endif
#if !defined(HOST)
__noinline
#endif
static b8 przydziel(void)
{
	b8 c = kurp;
	do
	{
		c++;
		if (c == ZNAK_POSTACI)
			c = TLO_HUD_ZN;
		if ((zn_uz[c] | zn_uzh[c]) == 0)
		{
			kurp = c;
			if (zn_jest[c])
			{
				b8 h = hasz(zn_kod[c], zn_atr[c]);
				b8 q = hz[h];
				if (q == c)
					hz[h] = zn_nast[c];
				else
				{
					while (zn_nast[q] != c)
						q = zn_nast[q];
					zn_nast[q] = zn_nast[c];
				}
				zn_jest[c] = 0;
			}
			return c;
		}
	} while (c != kurp);
	return NIC;
}
#ifdef TLO_SEKCJE
#pragma code(tlo_kod)
#endif

// Draw a cell from the shadow map. Charge one unit for a hit and more for a new pattern.
static b8 rysuj(b8 cx, b8 cy)
{
	b16 pos28 = (((b16)tlo_m28_hi[cy] << 8) | tlo_m28_lo[cy]) + cx;
	b16 pos40 = (((b16)tlo_m40_hi[cy] << 8) | tlo_m40_lo[cy]) + cx;
	b16 o = (((b16)tlo_woff_hi[cx] << 8) | tlo_woff_lo[cx]) + s_rzad[cy];
	wkol[pos28] = 0;
	if (tlo_pod[cy] && TEKST(cien_v[o + 1]) && tlo_geo == 0)
		o++;
	b8 k = cien_v[o], a = cien_c[o] & ATR_MASKA;
	b8 koszt = 1;
	b8 c = znajdz(k, a);
	if (c == NIC)
	{
		c = przydziel();
		if (c == NIC)
		{					// no free character, leave this cell alone
			tlo_l_brak_puli++;		// mark the shadow invalid using the unused bits
			cien_c[o] ^= 0x30;
			return koszt;
		}
		if (!gotowy_wzor(c, k, a))
		{
			tlo_policz(c, k, a);
			tlo_l_ogolna++;
			koszt = TLO_KOSZT_OGOLNY;
		}
		else
			koszt = TLO_KOSZT_GOTOWY;
		zn_kod[c] = k;
		zn_atr[c] = a;
		b8 h = hasz(k, a);
		zn_nast[c] = hz[h];
		hz[h] = c;
		zn_jest[c] = 1;
	}
#ifdef TLO_TEST
	else
		tlo_l_trafienia++;
#endif
	znak_na_ekran(pos40, c);
	return koszt;
}

// Scene changes
static void pole_czysc(void)
{
	b8 *e = (b8 *)EKRAN;
	for (b8 y = 0; y < 25; y++)
	{
		for (b8 x = 0; x < POLE_W; x++)
			e[x] = 0;
		e += 40;
	}
	for (b16 i = 0; i < 700; i++)
		wkol[i] = 0;
	qp_g = 0; qp_n = 0; qn_g = 0; qn_n = 0;
}

static void pula_czysc(void)
{
	for (b16 i = 0; i < 256; i++)
	{
		hz[i] = NIC;
		zn_jest[i] = 0;
		zn_uz[i] = 0;
		zn_uzh[i] = 0;
	}
	kurp = TLO_HUD_ZN;
}

// Rows 11 through 17 of the score panel stay empty during play. The title uses six of them.
#ifdef TLO_SEKCJE
#pragma data(title_data)
#endif
static const b8 credit_rows[] = {11, 12, 13, 15, 16, 17};
static const b8 credit_inks[] = {1, 7, 7, 3, 1, 3};
static const b8 credit_text[60] = {
	  0,  14,  15,  29,  19,  17,  24,   0,  12,  35, // DESIGN BY
	  0,   0,  30,  25,  21,  31,  28,  25,   0,   0, // TOKURO
	  0,  16,  31,  20,  19,  33,  11,  28,  11,   0, // FUJIWARA
	  0,  13,   7,   5,   0,  26,  25,  28,  30,   0, // C64 PORT
	 12,  31,  19,  22,  30,   0,  33,  19,  30,  18, // BUILT WITH
	  0,  25,  29,  13,  11,  28,   7,   5,   0,   0, // OSCAR64
};
#ifdef TLO_SEKCJE
#pragma data(data)
#pragma code(title_code)
#endif

static TLO_NIE_WKLEJAJ void reset_panel(void)
{
	czyste = 0;
	if (s_nr != TLO_S_TEKST || RAM8X(0x8805, 0) != 1)
	{
		// The T of TOKURO marks the panel. Character zero is a space.
		if (EKRAN[12 * 40 + HUD_X + 2] == 30)
			for (b8 x = 0; x < 10; ++x)
			{
				EKRAN[11 * 40 + HUD_X + x] = 0;
				EKRAN[12 * 40 + HUD_X + x] = 0;
				EKRAN[13 * 40 + HUD_X + x] = 0;
				EKRAN[15 * 40 + HUD_X + x] = 0;
				EKRAN[16 * 40 + HUD_X + x] = 0;
				EKRAN[17 * 40 + HUD_X + x] = 0;
			}
		return;
	}
	const b8 *text = credit_text;
	for (b8 row = 0; row < 6; ++row)
	{
		b16 pos = (b16)credit_rows[row] * 40 + HUD_X;
		for (b8 x = 0; x < 10; ++x)
		{
			EKRAN[pos + x] = *text++;
			KOLORY[pos + x] = credit_inks[row];
		}
	}
}

#ifdef TLO_SEKCJE
#pragma code(tlo_kod)
#endif

static void ustaw_scene(b8 s)
{
	s_nr = s;
	tlo_geo = tlo_sc_geo[s];
	s_cy = tlo_cy + (tlo_geo ? GEO_CY : 0);
	s_rzad = tlo_rzad + (tlo_geo ? GEO_RZAD : 0);
	b8 r = s * 3;
	s_t = tlo_sc_reg[r];
	b8 s1 = tlo_sc_reg[r + 1], s2 = tlo_sc_reg[r + 2];
	s_naj = tlo_sc_naj + (b16)s * 144;
	s_got = (b16)tlo_sc_got[s] << 8;
	for (b8 i = 0; i < TLO_Z0_KAFLI; i++)
	{
		b8 cy = s_cy[tlo_z0_k[i]];
		z0_poz_hi[i] = 0xff;
		if (cy != 0xff)
		{
			b16 p = (((b16)tlo_m40_hi[cy] << 8) | tlo_m40_lo[cy]) + tlo_z0_cx[i];
			z0_poz_lo[i] = (b8)p;
			z0_poz_hi[i] = p >> 8;
		}
	}
	for (b8 i = 0; i < 16; i++)
		kand[i] = (i < 8 && i != s_t && i != s1 && i != s2) ? 1 : 0;
#ifdef HOST
	host_rej[0] = s_t;
	host_rej[1] = s1;
	host_rej[2] = s2;
#else
	vic.color_back = s_t;
	vic.color_back1 = s1;
	vic.color_back2 = s2;
#endif
	pole_czysc();
	pula_czysc();
	wym_dyn = 0;
	wym_pole = 0;
#ifdef BANKI
	// Keep the three-byte call at the end of scene setup. A C call changes how Oscar64
	// passes registers here and moves the time-critical loops across page boundaries.
	__asm volatile {
		jsr reset_panel
	}
#else
	reset_panel();
#endif
}

// The game streams attributes first, then tile codes. One pointer stays at an endpoint while the
// other moves through the scene data. Only look up the scene when a pointer changes.
static void rozpoznaj(void)
{
	// The introduction, start and score screens share the text layout.
	b8 stan = RAM8X(0x8805, 0), pod = RAM8X(0x880A, 0);
	if (stan == 1 || stan == 2 || (stan == 3 && (pod == 12 || pod == 14)))
	{
		if (s_nr != TLO_S_TEKST)
			ustaw_scene(TLO_S_TEKST);
		ost_k = 0xffff;
		return;
	}
	if (stan == 3 && pod < 2)
		return;				// wait for fresh pointers after the wipe
	b16 k = RAM16(TLO_A_ZRODLO_KODY), a = RAM16(TLO_A_ZRODLO_ATR);
	if (k == ost_k && a == ost_a)
		return;
	ost_k = k;
	ost_a = a;
	for (b8 s = 0; s < TLO_SCEN; s++)
	{
		if ((k == tlo_sc_k0[s] && a >= tlo_sc_a0[s] && a <= tlo_sc_a1[s]) ||
		    (a == tlo_sc_a1[s] && k >= tlo_sc_k0[s] && k <= tlo_sc_k1[s]))
		{
			if (s != s_nr)
				ustaw_scene(s);
			return;
		}
	}
}

// Background entry points
#ifdef TLO_SEKCJE
#pragma code(tlo_kod_init)
#endif
TLO_NIE_WKLEJAJ void tlo_init(char scena)
{
	// load the score font and leave the panel blank until the first scan
	b8 *z = (b8 *)ZNAKI;
	for (b16 i = 0; i < TLO_HUD_ZN * 8; i++)
		z[i] = tlo_hud_chars[i];
	b8 *e = (b8 *)EKRAN;
	b8 *ke = (b8 *)KOLORY;
	for (b8 y = 0; y < 25; y++)
	{
		for (b8 x = 0; x < 40; x++)
		{
			e[x] = 0;
			ke[x] = 0;
		}
		e += 40;
		ke += 40;
	}
	// invalidate every shadow byte
	for (b16 i = 0; i < CIEN_N; i++)
	{
		cien_v[i] = VRAM[i] ^ 0xff;
		cien_c[i] = CRAM[i];
	}
	kur1 = 0; kur2 = 0; kurh = 0; klatka = 0; z2_pilne = 0;
	// Apply the initial scene on the first frame, when bank 5 is selected.
	s_nr = BEZ_SCENY;
	s_start = (b8)scena;
	ost_k = 0xffff;
	ost_a = 0xffff;
	qp_n = 0; qn_n = 0;
	wym_dyn = TLO_Z0 + TLO_Z1;
	wym_pole = TLO_Z2;
}

#ifdef TLO_SEKCJE
#pragma code(tlo_kod)
#endif
// Check the entire playfield again over the next few frames.
void tlo_odswiez(void)
{
	wym_pole = 0;
	czyste = 0;
}

// Four or more changes in a column usually mean a new scene. Speed up the scan for a full pass.
static void skanuj_pole(b8 n)
{
	while (n)
	{
		b8 bylo = qn_n;
		skanuj(TLO_Z0 + TLO_Z1 + kur2);
		if (z2_pilne)
			z2_pilne--;
		if ((b8)(qn_n - bylo) >= 4)
			z2_pilne = TLO_Z2;
		kur2++;
		if (kur2 == TLO_Z2)
			kur2 = 0;
		n--;
	}
}

#if !defined(HOST) && defined(BANKI)
extern b8 napisy_ile, napis_lo[], napis_hi[], napis_dl[];	// filled by rysuj_tekst
// Write whole strings outside the usual drawing limit. Each letter occupies a different C64
// column.
static void napisy(void)
{
	for (b8 nr = 0; nr < napisy_ile; nr++)
	{
		b16 o = (((b16)napis_hi[nr] << 8) | napis_lo[nr]) - 0x8440;
		for (b8 n = napis_dl[nr]; n; n--, o -= 32)
		{
			b8 strona = o >> 8, x = (b8)o;
			if (strona >= 4)
				continue;
			b8 cx = 27 - (b8)((b8)(strona << 3) | (x >> 5)), k = (x & 31) - 2;
			if (cx >= POLE_W || k >= 29)
				continue;			// leave the border and score panel to the regular scan
			b8 kod = RAM8X(0x8440, o), atr = RAM8X(0x8040, o);
			if (kod == cien_v[o] && atr == cien_c[o])
				continue;
			cien_v[o] = kod;
			cien_c[o] = atr;
			b8 cy = s_cy[k];
			if (cy == 0xff && tlo_geo == 0)
				cy = s_cy[k - 1];
			if (cy != 0xff)
				rysuj(cx, cy);
			zmiana = 1;
		}
	}
	napisy_ile = 0;
}
#endif

TLO_NIE_WKLEJAJ void tlo_klatka(void)
{
	zmiana = 0;
#if !defined(HOST) && defined(BANKI)
	b8 spozniony = petla_czas() >= TLO_CZAS_STOP;
#endif
	if (s_nr == BEZ_SCENY)
		ustaw_scene(s_start);
	rozpoznaj();
#if !defined(HOST) && defined(BANKI)
	if (napisy_ile && !tlo_oszczednie)	// defer the whole string when short of time
		napisy();
#endif
	// A refresh or scene change forces a scan even where the shadow already matches.
	for (b8 j = 0; j < TLO_WYMUS_NA_KLATKE && qn_n <= KOL_N - 32; j++)
	{
		if (wym_dyn < TLO_Z0 + TLO_Z1)
		{
			if (!wymus(wym_dyn))
				break;
			wym_dyn++;
		}
		else if (wym_pole < TLO_Z2)
		{
			if (!wymus(TLO_Z0 + TLO_Z1 + wym_pole))
				break;
			wym_pole++;
		}
		else
			break;
	}
	// Cycle through the rope, moving tiles, rope and scores, then the rest of the field. In a
	// busy frame check just the rope and winch.
	if (tlo_oszczednie)
		skanuj_z0();
	else if (!(klatka & 1))
	{
		skanuj_z0();
		if (klatka & 2)
			hud_skanuj();
	}
	else if (qn_n > KOL_N - 32)
		;				// save the time for drawing when the queue is nearly full
	else if (klatka & 2)
		skanuj_pole(TLO_Z2_NA_KLATKE);
	else
	{
		for (b8 j = 0; j < TLO_Z1_NA_KLATKE; j++)
		{
			skanuj(TLO_Z0 + kur1);
			kur1++;
			if (kur1 == TLO_Z1)
				kur1 = 0;
		}
	}
	if (!tlo_oszczednie)
		klatka++;
#if !defined(HOST) && defined(BANKI)
	for (b8 j = 0; j < 2 && !tlo_oszczednie && z2_pilne && qn_n <= KOL_N - 32 && petla_czas() < TLO_CZAS_PILNE; j++)
		skanuj_pole(1);			// one column takes about 1,200 cycles
#else
	if (z2_pilne && qn_n <= KOL_N - 32)
		skanuj_pole(2);
#endif
#if !defined(HOST) && defined(BANKI)
	// Spend spare time on extra columns during the introduction and scene changes.
	for (b8 j = 0; j < TLO_Z2_DODATKOWE && !tlo_oszczednie && qn_n < 32 && petla_czas() < TLO_CZAS_SKAN; j++)
		skanuj_pole(1);
#endif
	// Draw at least one queued cell, starting with the priority queue.
	b8 zostalo = tlo_oszczednie ? TLO_LIMIT_OSZCZ : TLO_LIMIT;
	while (zostalo)
	{
		b8 cx, cy;
		if (qp_n)
		{
			cx = qp_cx[qp_g];
			cy = qp_cy[qp_g];
			qp_g = (qp_g + 1) & (KOL_P - 1);
			qp_n--;
		}
		else if (qn_n)
		{
			cx = qn_cx[qn_g];
			cy = qn_cy[qn_g];
			qn_g = (qn_g + 1) & (KOL_N - 1);
			qn_n--;
		}
		else
			break;
		b8 koszt = rysuj(cx, cy);
#if !defined(HOST) && defined(BANKI)
		// In a normal cartridge frame stop at the raster deadline. If already late, use the fixed
		// budget instead.
		if (!spozniony && !tlo_oszczednie)
		{
			if (petla_czas() >= TLO_CZAS_STOP)
				break;
			continue;
		}
#endif
		if (koszt >= zostalo)
			zostalo = 0;
		else
			zostalo -= koszt;
	}
	if (zmiana || qp_n || qn_n)
		czyste = 0;
	else if (czyste < 255)
		czyste++;
}

// Redraw the whole field and score panel while the screen is blanked.
TLO_NIE_WKLEJAJ void tlo_wszystko(void)
{
	if (s_nr == BEZ_SCENY)
		ustaw_scene(s_start);
	rozpoznaj();
	qp_n = 0;
	qn_n = 0;
#if !defined(HOST) && defined(BANKI)
	napisy_ile = 0;
#endif
	for (b16 i = 0; i < CIEN_N; i++)
	{
		cien_v[i] = VRAM[i];
		cien_c[i] = CRAM[i];
	}
	for (b8 n = 0; n < TLO_HUD_N; n++)
		hud_zmiana(n);
	for (b16 i = 0; i < 700; i++)
		wkol[i] = 0;
	for (b8 cx = 0; cx < POLE_W; cx++)
	{
		const b8 *pv = cien_v + (((b16)tlo_woff_hi[cx] << 8) | tlo_woff_lo[cx]);
		const b8 *pc = cien_c + (((b16)tlo_woff_hi[cx] << 8) | tlo_woff_lo[cx]);
		b8 *e = (b8 *)EKRAN + cx, *ke = (b8 *)KOLORY + cx;
		b8 pk = 0, pa = 0xff, pz = NIC;		// previous tile in this column, $FF is never a valid attribute
		for (b8 cy = 0; cy < 25; cy++)
		{
			b8 r = s_rzad[cy], k = pv[r], a = pc[r] & ATR_MASKA;
			if (tlo_pod[cy] && TEKST(pv[r + 1]) && tlo_geo == 0)
			{
				rysuj(cx, cy);
				pz = NIC;
			}
			else if (k != pk || a != pa || pz == NIC)
			{
				rysuj(cx, cy);
				pk = k;
				pa = a;
				pz = *e;
				if (zn_kod[pz] != k || zn_atr[pz] != a || pz < TLO_HUD_ZN)
					pz = NIC;		// no free character, keep the old cell
			}
			else
			{
				b8 stary = *e;
				if (stary >= TLO_HUD_ZN)
				{
					if (zn_uz[stary] == 0)
						zn_uzh[stary]--;
					zn_uz[stary]--;
				}
				zn_uz[pz]++;
				if (zn_uz[pz] == 0)
					zn_uzh[pz]++;
				*e = pz;
				*ke = zn_kol[pz];
			}
			e += 40;
			ke += 40;
		}
	}
	wym_dyn = TLO_Z0 + TLO_Z1;
	wym_pole = TLO_Z2;
	z2_pilne = 0;
}

// Number of steps in a full scan under the normal four-step schedule.
char tlo_obieg(void)
{
	b8 obieg = 4 * OBIEG(TLO_Z2, TLO_Z2_NA_KLATKE);
	if (4 * OBIEG(TLO_Z1, TLO_Z1_NA_KLATKE) > obieg)
		obieg = 4 * OBIEG(TLO_Z1, TLO_Z1_NA_KLATKE);
	return obieg + 1;
}

// Both queues must be empty for a full pass without changes. This only describes completed scans.
char tlo_bezczynne(void)
{
	return qp_n == 0 && qn_n == 0 && wym_dyn == TLO_Z0 + TLO_Z1 && wym_pole == TLO_Z2 && czyste >= tlo_obieg();
}

char tlo_scena(void)
{
	return s_nr;
}

#ifdef TLO_TEST
unsigned tlo_test_zaleglosc(void)		// queued cells after a step
{
	return (unsigned)qp_n + qn_n;
}
#endif
#ifdef TLO_SEKCJE
#pragma code(code)
#endif
