// Wolves climb the ladder to grab the basket. The attack jump table starts at $30eb.
// ROM $308B-$3389
#include "pamiec.h"
#include "procedury.h"

// Tile drawing
u16 kafle_rysuj_3x3(u16 de, u16 hl)		// $3307  Three rows of three tiles.
{
	do
	{
		*ZAPIS(hl) = bajt_czytaj(de);
		*ZAPIS(hl + 1) = bajt_czytaj(de + 1);
		*ZAPIS(hl + 2) = bajt_czytaj(de + 2);
		de += 3;
		hl += 0x20;
		kafle3x3_licznik++;
	} while (kafle3x3_licznik != 3);
	kafle3x3_licznik = 0;
	wy_de = de;
	wy_c = 0x1D;
	return hl;
}

u16 kafle_rysuj_2x2(u16 de, u16 hl)		// $3325  Copy four cells clockwise starting at HL.
{
	u8 *z = ZAPIS(hl);
	if (de < 0x8000)			// One lookup covers the four tiles.
	{
		const u8 *p = ROMW(de);
		z[0] = p[0];
		z[1] = p[1];
		z[0x21] = p[2];
		z[0x20] = p[3];
	}
	else
	{
		z[0] = bajt_czytaj(de);
		z[1] = bajt_czytaj(de + 1);
		z[0x21] = bajt_czytaj(de + 2);
		z[0x20] = bajt_czytaj(de + 3);
	}
	wy_c = 0x20;
	return hl + 0x20;
}

// Correct the pack's position ($323e).
static void wilki_atak_koryguj_polozenie(u16 ix, u8 b)	// B=0 means 256 passes.
{
	u16 n = b ? b : 256, hl;
	u8 a;
	for (; n; n--, ix += 2)
	{
		if (bajt_czytaj(ix + 1) != 0x8C)
			continue;
		a = bajt_czytaj(ix);			// $324D  Adjust one object.
		if (a < 0x40)
			continue;
		hl = 0x8C00 | (u8)(a + 5);		// Fractional part of B in field 5.
		a = bajt_czytaj(hl);
		bajt_pisz(hl, (u8)(a - 0x40));
		if (a >= 0x40)
			continue;
		hl++;					// Propagate borrow into field 6.
		bajt_pisz(hl, (u8)(bajt_czytaj(hl) - 1));
	}
}

// State 1 starts the attack
static void wilki_atak_stan1_start(void)	// $30F1
{
	u16 hl;
	u8 k, o;
	const u8 *p;
	for (k = 0; k < 4; k++)
	{
		o = OB_Z_LO(MEM(0x8920 + 2 * k));
		p = ROMW(T_wilki_atak_pozycje_start + 4 * k);	// Keep X valid through all four table reads. The last store sets the boulder's attributes.
		f_a[o] = p[0];
		f_b[o] = p[1];
		f_kod[o] = p[2];
		f_atr[o] = p[3];
		f_pred_plus[o] = 0x30;
	}
	wilki_atak_licznik = 0x0C;
	wilki_atak_stan++;
	hl = 0x84C2;				// Clear a 3 by 3 block at video RAM + $0c2 using tile $10.
	for (k = 0; k < 3; k++)
	{
		wypelnij_bajtami(0x10, 3, hl);
		hl += 0x20;
	}
	MEM(0x8F4B) = 0x70;			// Attack script at $3370.
	MEM(0x8F4C) = 0x33;
	zagraj_efekt_0e();
	wilki_atak_koryguj_polozenie(0x8920, 4);	// Both calls must adjust the same four pointers.
	// $3148-$3162  Arcade checksum locations $68ac and $3278.
}

// State 2 moves the pack
static void wilki_atak_zapisz_sprajty(u8 yo)	// $31E5  Place the other three wolves relative to the leader.
{
	u8 c = f_a[yo], b = f_b[yo], o;
	o = OB_Z_LO(MEM(0x8922));		// Offset (0, 2).
	f_a_ul[o] = f_a_ul[yo];
	f_a[o] = c;
	f_b_ul[o] = f_b_ul[yo];
	f_b[o] = (u8)(b + 2);
	o = OB_Z_LO(MEM(0x8924));		// Offset (2, 0).
	f_a_ul[o] = f_a_ul[yo];
	f_a[o] = (u8)(c + 2);
	f_b_ul[o] = f_b_ul[yo];
	f_b[o] = b;
	o = OB_Z_LO(MEM(0x8926));		// Offset (2, 2).
	f_a_ul[o] = f_a_ul[yo];
	f_a[o] = (u8)(c + 2);
	f_b_ul[o] = f_b_ul[yo];
	f_b[o] = (u8)(b + 2);
	wilki_atak_koryguj_polozenie(0x8920, 4);
}

static void wilki_atak_stan2_ruch(void)		// $316E
{
	u8 yo, a, t;
	u16 sp;
	if (wilki_atak_licznik)
	{
		wilki_atak_licznik--;
		return;
	}
	yo = OB_Z_LO(MEM(0x8920));			// The first pointer selects the leader.
	sp = MEM16(0x8F4B);
	a = R(sp);
	if (a)
	{
		t = (u8)(a + f_b_ul[yo]);		// Add the script byte to B (fields 5 and 6).
		if (t < a)
			f_b[yo]++;
		f_b_ul[yo] = t;
		a = R(sp + 1);				// Change in A.
		sp += 2;
		MEM(0x8F4B) = (u8)sp;
		MEM(0x8F4C) = (u8)(sp >> 8);
	}
	else
	{
		f_pred_plus[yo]++;			// Accelerate at the end of the script.
		if (!f_pred_plus[yo])
			f_a[yo]++;
		a = f_pred_plus[yo];
	}
	t = (u8)(a + f_a_ul[yo]);			// Update A (fields 3 and 4).
	if (t < a)
		f_a[yo]++;
	f_a_ul[yo] = t;
	if (!wilki_atak_chwyt)
	{
		a = f_a[yo];
		a = (u8)((a << 3) | (a >> 5));		// Rotate left three times.
		a += 0x18;				// A in pixels.
		if (mama_a < a)				// The pack caught the player.
		{
			mama_schwytana_stan = 1;
			wilki_atak_chwyt = 1;
			MEM(0x8F4B) = 0x48;		// Capture script at $3348.
			MEM(0x8F4C) = 0x33;
			zagraj_efekt_0f();
		}
	}
	else if (f_a[yo] >= 0x1B)			// The pack reached the end of the path.
	{
		wilki_atak_licznik = f_a[yo];
		wilki_atak_stan++;
		zagraj_efekt_0f();
	}
	wilki_atak_zapisz_sprajty(yo);
}

// Attack sequence
static void mama_schwytana_krok(void)		// $32BD  Run after each step.
{
	u8 a = mama_schwytana_stan;
	if (!a || a > 2)
		return;
	if (a == 2)
	{
		mama_a += 2;			// $32E8  The basket falls.
		if (mama_a < 0xDB)
		{
			mama_synchronizuj_czesci();
			return;
		}
		zagraj_stop15_efekt_03_11();
		if (MEM(0x8083))		// Colour RAM + $083.
			return;
		mama_trafiona = 1;		// Lose a life.
		mama_schwytana_stan++;
		return;
	}
	odliczanie_utworu_zakonczone = 0;	// $32C7  Capture.
	MEM(0x8D22) = 0x20;
	zagraj_utwor_14();
	mama_schwytana_stan++;
	// $32D6-$32E7  Arcade checksum over $0779-$0798.
}

u8 wilki_atak_koordynator(void)			// $308B
{
	u8 k = 0;
	if (!drabina_gotowa)
		return 0;
	if (wilki_atak_stan)				// $30E0  Dispatch the attack state.
	{
		switch (wilki_atak_stan & 3)
		{
		case 1: wilki_atak_stan1_start(); break;
		case 2: wilki_atak_stan2_ruch(); break;
		// Only the two attack states have work to do here.
		}
		mama_schwytana_krok();
		return 0;
	}
	for (xi = OB_WILKI; xi < OB_WILKI + 17; xi++)	// $30A3  Find four free objects of type 0 or 5 with field 1 clear.
	{
		if (f_aktywny[xi] && f_aktywny[xi] != 5)
			continue;
		if (f_zawieszony[xi])
			continue;
		MEM(0x8920 + k) = ob_adr_lo[xi];
		MEM(0x8921 + k) = ob_adr_hi[xi];
		f_aktywny[xi] = 5;
		f_stan[xi] = 0x10;
		k += 2;
		if (k == 8)
		{
			wilki_atak_stan = 1;
			drabina_licznik_klatek = 0x20;
			return 0;
		}
	}
	wilki_atak_wskazniki = 0;
	return 0;
}

#ifdef ODSTEP_WILKOW
// The VIC-II has eight sprites per 21-line band. A wolf and its balloon use two of them. Space
// out groups of three or more to keep the basket visible.
static u8 lot_nr[6], lot_y[6], lot_co;
static __noinline void lot_odstepy(void)
{
	u8 n = 0, i, j;
#pragma unroll(full)
	for (i = OB_WILKI; i < OB_BALONY + 5; i++)
		lot_stoi[i] &= 2;		// Value 2 waits for an opening before taking a balloon.
	for (i = OB_WILKI; i < OB_WILKI + 6; i++)
		if (f_stan[i] == 5 && f_aktywny[i])
		{
			u8 y = MEM(0x8842 + (u8)(i << 2));
			lot_nr[n] = i;
			lot_y[n] = (numer_rundy & 1) ? (u8)(0 - y) : y;	// Increases in the direction of travel.
			n++;
		}
	if (n < 3)
		return;
	// Check each pair once. The lower slot wins ties. Use byte differences even at the edge of
	// the screen.
	for (i = 1; i < n; i++)
	{
		u8 y = lot_y[i];
		for (j = 0; j < i; j++)
		{
			u8 d = lot_y[j] - y;
			if (d < ODSTEP_LINII)
				lot_stoi[lot_nr[i]] = 1;
			else if (d > 256 - ODSTEP_LINII)
				lot_stoi[lot_nr[j]] = 1;
		}
	}
	for (i = 0; i < n; i++)
	{
		u8 w = lot_nr[i];
		if (lot_stoi[w] != 1)
			continue;
		u8 para = f_z20[w];
		for (j = OB_BALONY; j < OB_POCISKI; j++)
			if (f_z20[j] == para && f_stan[j] == 5)
				lot_stoi[j] = 1;
	}
}

// Count sprites within two cells of the launch line at A=4 on the cliff or $1d on the ground.
static __noinline void lot_pas(void)
{
	u8 c = 0, w = (numer_rundy & 1) ? 0x1F : 0x06;
	pas_odlot = 0;
#pragma unroll(full)
	for (u8 i = 0; i < NOB; i++)
		if ((u8)(w - f_a[i]) < 5 && ((f_aktywny[i] | f_zawieszony[i]) & 1))
		{
			c++;
			if (i >= OB_WILKI && i < OB_WILKI + 6 && (u8)(f_stan[i] - 4) < 2)
				pas_odlot = 1;
		}
	pas_ile = c;
}
#endif

void wilki_krok_14_obiektow(void)		// $3377  Fourteen objects at $8ae0 cover six wolves, five balloons and three shots.
{
#ifdef ODSTEP_WILKOW
	lot_co = (lot_co + 1) & 3;		// Recount each group every fourth tick.
	if (lot_co == 0)
		lot_odstepy();
	else if (lot_co == 2)
		lot_pas();
#endif
#ifndef HOST
#pragma unroll(full)
#endif
	for (u8 i = OB_WILKI; i < OB_WILKI + 14; i++)
		if ((f_aktywny[i] | f_zawieszony[i]) & 1)	// Skip the call for inactive slots.
		{
			xi = i;
			wilk_krok_automatu();
		}
	xi = OB_WILKI + 14;
}
