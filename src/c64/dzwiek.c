// SID playback runs from the frame interrupt. The game loop only queues commands.
// Zero stops all sounds. Bit 7 stops one sound. A start request can replace the lowest-priority
// sound in the six slots.
// Add DZW_KWANTY once per frame in 8.8 fixed point. Advance by whole ticks and decode a note
// only when its timer expires.
// Commands $01 through $14 use per-frame pitch and volume tables.
// Effects take voices 3 and 2 first. Voice 1 remains available for the melody. The sustain level
// carries the volume.
#include "dzwiek.h"
#include "sound.h"

typedef unsigned char d8;
typedef unsigned short d16;

#if defined(HOST) || defined(DZW_TEST)
void host_sid(unsigned r, unsigned char v);
#define SID(r, v)	host_sid(r, v)
#define DZW_ZP
#else
#define SID(r, v)	(*(volatile d8 *)(0xd400 + (r)) = (v))
#define DZW_ZP	__zeropage
#endif

#define SLOTOW		6
#define FALA_PROST	0x40
#define FALA_SZUM	0x80
#define BRAK		0xFF
#define WERBEL_TON	0x0F			// High frequency byte for the snare tone.
#define WERBEL_SZUM	0xFF
#define KOLEJKA		16			// At most one command per logic tick.

static DZW_ZP d8 z_n, z_nr, z_sus, z_nowa, z_i;	// Scratch bytes used only by the IRQ.

// The game writes commands and the IRQ consumes them.
static volatile d8 k_dane[KOLEJKA], k_pisz, k_czytaj;

// Six sound slots
d8 s_nr[SLOTOW], s_fl[SLOTOW];			// Sound number (zero if free) and playback flag.
d8 o_lo[SLOTOW], o_hi[SLOTOW], o_gl[SLOTOW];	// SID frequency and AY volume for this frame.
static d8 o_fala[SLOTOW], o_nowa[SLOTOW];	// Waveform and note onset.
static d8 s_szyb[SLOTOW];			// Channel + 1 for a note with constant pitch, zero for full processing.
static d8 o_nr[SLOTOW];				// Sound heard this frame, including a sound on its last tick.
static d8 o_zm[SLOTOW];				// Set when pitch, volume or note changes.
static d8 o_start[SLOTOW];			// A new sound uses its first tick for setup.
static d8 e_lo[SLOTOW], e_hi[SLOTOW];		// Next effect frame.

// Three music channels
static d8 q_dl[3], q_tk[3], q_tempo[3];		// Units left in this note, ticks left in this unit and tempo.
static d8 q_lo[3], q_hi[3];			// Stream offset.
static d8 q_baza[3], q_gl0[3], q_gl[3], q_zm[3], q_tryb[3];
static d8 q_flo[3], q_fhi[3], q_nowa[3];
static d8 kwant_ul;				// Fraction carried over to the next frame.
static d8 q_wk[3], o_werb[SLOTOW];			// Snare position. The slot stores frame + 1 so zero means an ordinary note.

// SID voices
static d8 g_slot[3], g_sus[3], g_fala[3];	// Source, sustain and waveform. BRAK means silence.
static d8 g_zr[3];				// Assigned slot or BRAK.
static d8 przydziel;				// Reassign voices when the active sounds change.

#if !defined(HOST) && defined(BANKI)
#pragma data(bdane8)
#endif
// Map logarithmic AY volume to linear SID sustain. Lift levels 6 to 9 so quiet music remains
// audible under effects.
static const d8 glos_tab[16] = { 0x00, 0x10, 0x10, 0x10, 0x20, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x90, 0xA0, 0xC0, 0xD0, 0xF0 };
// A short pitched sound followed by fading high noise gives the snare its attack.
#define WERBEL_N	7
static const d8 werbel_fala[WERBEL_N] = { FALA_PROST, FALA_SZUM, FALA_SZUM, FALA_SZUM, FALA_SZUM, FALA_SZUM, FALA_SZUM };
static const d8 werbel_hi[WERBEL_N] = { WERBEL_TON, WERBEL_SZUM, WERBEL_SZUM, WERBEL_SZUM, WERBEL_SZUM, WERBEL_SZUM, WERBEL_SZUM };
static const d8 werbel_sus[WERBEL_N] = { 0xF0, 0xA0, 0x60, 0x30, 0x20, 0x10, 0x00 };
#if !defined(HOST) && defined(BANKI)
#pragma data(data)
#endif

void dzwiek_polecenie(d8 p)
{
	d8 n = (k_pisz + 1) & (KOLEJKA - 1);
	if (n == k_czytaj)
		return;				// Drop the command if the ring is full.
	k_dane[k_pisz] = p;
	k_pisz = n;
}

void dzwiek_init(void)
{
	k_pisz = 0;
	k_czytaj = 0;
	for (d8 i = 0; i < SLOTOW; i++)
	{
		s_nr[i] = 0;
		s_fl[i] = 0;
		o_gl[i] = 0;
		o_nr[i] = 0;
		o_zm[i] = 0;
		o_werb[i] = 0;
		s_szyb[i] = 0;
	}
	for (d8 i = 0; i < 25; i++)
		SID(i, 0);
	for (d8 g = 0; g < 3; g++)
	{
		g_slot[g] = BRAK;
		g_sus[g] = 0;
	}
	SID(3, 0x08);				// Half pulse width, shortest attack and decay.
	SID(10, 0x08);
	SID(17, 0x08);
	SID(24, 0x0F);
	przydziel = 1;
	kwant_ul = 0;
}

#if !defined(HOST) && defined(BANKI)
#pragma code(bkod8)
#endif

// Sound commands ($0040-$00ab)
static d8 znajdz_slot(d8 nr)			// Find this sound or return BRAK.
{
	for (d8 i = 0; i < SLOTOW; i++)
		if (s_nr[i] == nr)
			return i;
	return BRAK;
}

static void polecenie(d8 p)
{
	d8 nr = p & 0x7F, i;
	if (p == 0)
	{
		for (i = 0; i < SLOTOW; i++)
		{
			s_nr[i] = 0;
			s_fl[i] = 0;
		}
		return;
	}
	if (nr >= 0x2B)
		return;
	i = znajdz_slot(nr);
	if (p & 0x80)
	{
		if (i != BRAK)
		{
			s_nr[i] = 0;
			s_fl[i] = 0;
		}
		return;
	}
	if (i == BRAK)
	{
		i = znajdz_slot(0);
		if (i == BRAK)			// Evict the lowest priority only for a request of equal or higher priority.
		{
			d8 m = s_nr[0];
			i = 0;
			for (d8 j = 1; j < SLOTOW; j++)
				if (s_nr[j] < m)
				{
					m = s_nr[j];
					i = j;
				}
			if (nr < m)
				return;
		}
		s_nr[i] = nr;
	}
	s_fl[i] = 0;
}

static void utwor_start(d8 u)			// Channel template and stream pointers at $03ce.
{
	d8 p = u + u + u;
	for (d8 c = 0; c < 3; c++)
	{
		q_dl[c] = 1;
		q_tk[c] = 1;
		q_tempo[c] = 0;
		q_baza[c] = 0;
		q_gl0[c] = 0;
		q_gl[c] = 0;
		q_zm[c] = 0xFF;
		q_tryb[c] = 0;
		q_flo[c] = 0;
		q_fhi[c] = 0;
		q_lo[c] = dzw_utwor_lo[p];
		q_hi[c] = dzw_utwor_hi[p];
		p++;
	}
}

static void szybkie_kasuj(void)
{
#ifndef HOST
#pragma unroll(full)
#endif
	for (d8 i = 0; i < SLOTOW; i++)
		s_szyb[i] = 0;
}

static void starty(void)			// Start pending slots
{
	szybkie_kasuj();
	for (d8 i = 0; i < SLOTOW; i++)
	{
		d8 nr = s_nr[i];
		if (!nr || s_fl[i])
			continue;
		if (nr >= 0x18)
		{
			utwor_start(nr - 0x18);
			s_nr[i] = 0;		// Release the tune selection slot immediately.
			for (d8 j = 0; j < i; j++)	// Earlier slots already played one tick of the old tune.
				if (s_nr[j] >= 0x15)
					o_start[j] = 1;
			continue;
		}
		s_fl[i] = 1;
		o_nowa[i] = 1;
		o_start[i] = 1;
		o_zm[i] = 1;
		if (nr <= 0x14)
		{
			o_werb[i] = 0;
			e_lo[i] = dzw_ef_start_lo[nr];
			e_hi[i] = dzw_ef_start_hi[nr];
			o_fala[i] = dzw_ef_szum[nr] ? FALA_SZUM : FALA_PROST;
		}
	}
}

// Decode through the next note or rest. Return 1 at the end of the stream ($0210-$0319).
static d8 nastepny_bajt(d8 c)
{
	const d8 *w = dzw_strum + (((d16)q_hi[c] << 8) | q_lo[c]);
	for (;;)
	{
		d8 b = *w++;
		d8 n = b & 0x1F;
		if (n != 0x1F)
		{
			d8 e = b >> 5, dl = 0x80;
			if (e)
				dl = (d8)1 << (e - 1);
			q_dl[c] = dl;
			if (n)
			{
				d8 f = q_baza[c] + n - 1;
				if (f < 60)
				{
					q_flo[c] = dzw_nuta_lo[f];
					q_fhi[c] = dzw_nuta_hi[f];
				}
				q_gl[c] = q_gl0[c];
				q_nowa[c] = 1;
			}
			break;
		}
		switch (b >> 5)
		{
		case 0: q_baza[c] = *w++ << 1; break;
		case 1: q_tempo[c] = dzw_tempo[*w++]; q_tk[c] = q_tempo[c]; break;
		case 2: q_gl0[c] = *w++; break;
		case 3: q_zm[c] = *w++; break;
		case 4: q_tryb[c] = *w++; break;
		case 5: s_nr[5] = *w++; s_fl[5] = 0; s_szyb[5] = 0; break;
		case 6:
			w = dzw_strum + (d16)((((d16)w[1] << 8) | w[0]) - DZW_BAZA);
			break;
		default:
			return 1;
		}
	}
	d16 o = (d16)(w - dzw_strum);
	q_lo[c] = (d8)o;
	q_hi[c] = o >> 8;
	return 0;
}

static d8 sekwencer(d8 c, d8 n)			// Advance channel c by n ticks. Return 1 at end of stream.
{
	d8 kw = n;
	while (n >= q_tk[c])
	{
		n -= q_tk[c];
		kw--;				// Keep the pitch steady on the last tick of a unit.
		q_tk[c] = q_tempo[c];
		q_dl[c]--;
		if (q_dl[c] == 0)
		{
			if (nastepny_bajt(c))
				return 1;
		}
		else if (q_dl[c] & 1)
		{
			d8 v = q_gl[c] + q_zm[c];
			if (!(v & 0x80))
				q_gl[c] = v;
		}
		if (q_tk[c] == 0)		// A zero tempo counter wraps to 256 ticks.
			q_tk[c] = 255;
	}
	q_tk[c] -= n;
	if (q_tryb[c] == 1)			// Increase the period by one per tick to lower the pitch.
	{
		d8 h = q_fhi[c];
		d16 f = ((d16)h << 8) | q_flo[c];
		for (; kw; kw--)
			f -= dzw_spadek[h];
		q_flo[c] = (d8)f;
		q_fhi[c] = f >> 8;
	}
	return 0;
}

static void slot_muzyka(d8 i, d8 c, d8 n)	// Slot i plays channel c ($15 to $17).
{
	q_nowa[c] = 0;
	if (o_start[i])
	{
		o_start[i] = 0;
		n--;
	}
	if (sekwencer(c, n))
	{
		s_nr[i] = 0;
		s_fl[i] = 0;
		o_gl[i] = 0;
		o_nr[i] = 0;
		przydziel = 1;
		return;
	}
	d8 gl = q_gl[c] & 15;
	if (q_nowa[c])
		o_nowa[i] = 1;
	else if (gl == o_gl[i] && !q_tryb[c])
		return;				// Unit ended without a pitch or volume change.
	o_werb[i] = 0;
	o_zm[i] = 1;
	o_gl[i] = gl;
	if (q_tryb[c] >= 2)			// A nonzero volume and noise period from 257 to 512 select the snare.
	{
		if (q_nowa[c])
			q_wk[c] = 0;
		else if (q_wk[c] < WERBEL_N - 1)
			q_wk[c]++;
		if (q_gl0[c])
			o_werb[i] = q_wk[c] + 1;
		o_fala[i] = FALA_SZUM;
		o_lo[i] = 0;
		o_hi[i] = WERBEL_SZUM;
	}
	else
	{
		o_fala[i] = FALA_PROST;
		o_lo[i] = q_flo[c];
		o_hi[i] = q_fhi[c];
	}
}

static void slot_efekt(d8 i, d8 nr)
{
	d16 p = ((d16)e_hi[i] << 8) | e_lo[i];
	o_start[i] = 0;
	o_zm[i] = 1;
	// Effects fit in four pages addressed by an eight-bit offset.
#define EFEKT(s) { d8 x = e_lo[i]; gl = (dzw_ef_gl + 256 * s)[x]; if (gl) { o_lo[i] = (dzw_ef_lo + 256 * s)[x]; o_hi[i] = (dzw_ef_hi + 256 * s)[x]; } }
	d8 gl;
	switch (e_hi[i])			// Silence leaves the last pitch in place.
	{
	case 0: EFEKT(0) break;
	case 1: EFEKT(1) break;
#if DZW_STRONY == 4
	case 2: EFEKT(2) break;
	default: EFEKT(3) break;
#else
	default: EFEKT(2) break;
#endif
	}
#undef EFEKT
	o_gl[i] = gl;
	p++;
	if ((d8)p == dzw_ef_start_lo[nr + 1] && (d8)(p >> 8) == dzw_ef_start_hi[nr + 1])
	{
		if (dzw_ef_petla_hi[nr] == 0xFF)	// Free the slot but play its last frame.
		{
			s_nr[i] = 0;
			s_fl[i] = 0;
			return;
		}
		p = ((d16)dzw_ef_petla_hi[nr] << 8) | dzw_ef_petla_lo[nr];
	}
	e_lo[i] = (d8)p;
	e_hi[i] = p >> 8;
}

// SID voices
static inline void glos(const d8 g, const d8 r, d8 i)	// Play slot i on voice g, starting at register r.
{
	z_sus = glos_tab[o_gl[i]];
	z_nowa = o_nowa[i];
	if (o_werb[i])
	{
		d8 w = o_werb[i] - 1;
		d8 fala = werbel_fala[w];
		g_slot[g] = i;
		g_sus[g] = werbel_sus[w];
		g_fala[g] = fala;
		SID(r, 0);
		SID(r + 1, werbel_hi[w]);
		SID(r + 6, werbel_sus[w]);
		if (z_nowa)
			SID(r + 4, fala);		// Retrigger the attack.
		SID(r + 4, fala | 1);
		o_nowa[i] = 0;
		return;
	}
	SID(r, o_lo[i]);
	SID(r + 1, o_hi[i]);
	if (g_slot[g] != i)
	{
		g_slot[g] = i;
		z_nowa = 1;
	}
	// To raise sustain by more than two steps, retrigger the envelope. Ignore smaller rises.
	if (z_sus > g_sus[g] && (g_sus[g] == 0 || (d8)(z_sus - g_sus[g]) > 0x20))
		z_nowa = 1;
	if (o_fala[i] != g_fala[g])
		z_nowa = 1;
	if (z_nowa)
	{
		d8 fala = o_fala[i];
		SID(r + 6, z_sus);
		SID(r + 4, fala);
		if (z_sus)
			SID(r + 4, fala | 1);
		g_sus[g] = z_sus;
		g_fala[g] = fala;
		o_nowa[i] = 0;
	}
	else if (z_sus < g_sus[g])
	{
		SID(r + 6, z_sus);
		g_sus[g] = z_sus;
	}
}

static void przydzial(void)
{
	d8 muz[3], i, ef = BRAK, ef2 = BRAK, ef3 = BRAK;
	muz[0] = BRAK;
	muz[1] = BRAK;
	muz[2] = BRAK;
	for (i = 0; i < SLOTOW; i++)		// Assign effects from the highest priority down.
	{
		d8 nr = o_nr[i];
		if (!nr)
			continue;
		if (nr >= 0x15)
			muz[nr - 0x15] = i;
		else if (ef == BRAK || nr >= o_nr[ef])
		{
			ef3 = ef2;
			ef2 = ef;
			ef = i;
		}
		else if (ef2 == BRAK || nr >= o_nr[ef2])
		{
			ef3 = ef2;
			ef2 = i;
		}
		else if (ef3 == BRAK || nr >= o_nr[ef3])
			ef3 = i;
	}
	g_zr[0] = muz[0];
	g_zr[1] = muz[1];
	g_zr[2] = muz[2];
	if (ef != BRAK)
	{
		g_zr[2] = ef;
		if (ef2 != BRAK)
		{
			g_zr[1] = ef2;
			if (ef3 != BRAK && muz[0] == BRAK)
				g_zr[0] = ef3;
		}
		else if (muz[2] != BRAK && muz[1] == BRAK)
			g_zr[1] = muz[2];
	}
}

#define GLOS(g, r) \
	z_i = g_zr[g]; \
	if (z_i == BRAK) \
	{ \
		if (g_slot[g] != BRAK) \
		{ \
			g_slot[g] = BRAK; \
			g_sus[g] = 0; \
			SID(r + 6, 0); \
			SID(r + 4, g_fala[g]); \
		} \
	} \
	else if (o_zm[z_i] || g_slot[g] != z_i) \
		glos(g, r, z_i);

DZW_PRZERWANIE void dzwiek_klatka(void)
{
	while (k_czytaj != k_pisz)
	{
		szybkie_kasuj();
		polecenie(k_dane[k_czytaj]);
		k_czytaj = (k_czytaj + 1) & (KOLEJKA - 1);
		starty();
	}
	d16 k = (d16)kwant_ul + DZW_KWANTY;
	kwant_ul = (d8)k;
	z_n = k >> 8;
#ifndef HOST
#pragma unroll(full)
#endif
	for (d8 i = 0; i < SLOTOW; i++)
	{
		d8 m = s_szyb[i];
		if (m && (q_tk - 1)[m] > z_n)	// Skip decoding while pitch and volume remain steady.
		{
			(q_tk - 1)[m] -= z_n;
			o_zm[i] = 0;
			continue;
		}
		z_nr = s_nr[i];
		if (!(z_nr | o_nr[i]))		// This slot was already silent.
			continue;
		o_zm[i] = 0;
		if (z_nr && !s_fl[i])		// Stream command 5 requests another sound.
			starty();
		if (z_nr >= 0x18)
			z_nr = 0;
		if (z_nr != o_nr[i])		// Reassign voices after any slot change.
		{
			o_nr[i] = z_nr;
			przydziel = 1;
		}
		if (!z_nr)
			continue;
		if (z_nr < 0x15)
			slot_efekt(i, z_nr);
		else
		{
			z_nr -= 0x15;
			if (q_tk[z_nr] > z_n && !q_tryb[z_nr] && !o_start[i])
				q_tk[z_nr] -= z_n;
			else
				slot_muzyka(i, z_nr, z_n);
			s_szyb[i] = s_nr[i] && s_fl[i] && !q_tryb[z_nr] && !o_start[i] ? z_nr + 1 : 0;
		}
	}
	if (przydziel)
	{
		przydziel = 0;
		przydzial();
	}
	GLOS(0, 0)
	GLOS(1, 7)
	GLOS(2, 14)
}
#if !defined(HOST) && defined(BANKI)
#pragma code(code)
#endif
