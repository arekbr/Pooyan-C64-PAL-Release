// Wolves gathering on the ledge ($2d7c).
// ROM $2D78-$2E35
#include "pamiec.h"
#include "procedury.h"

// State 0 at $2d80. Spawn when the number taken minus two differs from the number on screen.
static void skala_dodaj_wilka(void)
{
	u8 a = (u8)(liczba_swinek_zabranych - 2);
	u16 hl, hh;
	if (a == skala_wilki_pokazane)
		return;
	skala_wilki_pokazane++;
	a = skala_liczba_wilkow;
	if (a >= 4)
	{
		a = zabezp_inicjaly_suma_zla;		// The nonzero accumulator indexes the positions at $2db8.
		if (!a)
			return;
	}
	skala_liczba_wilkow++;				// $2D98
	a = R(T_skala_pozycje_wilkow + a);		// Tile address low byte ($97, $93, $8f or $8a).
	MEM(0x8F19) = a;				// The tile lies on page $84.
	MEM(0x8F1A) = 0x84;
	hl = 0x8F26;					// $2DAA  HL equals $8f26 plus twice the count. DJNZ treats zero as 256.
	a = skala_liczba_wilkow;
	do
	{
		hl += 2;
	} while (--a);
	MEM(hl) = 0x10;					// Slot counter.
	hh = hl & 0xFF00;				// Keep the high byte of HL.
	MEM(hh | 0x14)++;
	MEM(hh | 0x16) = 0x10;
}

// State 1 at $2dbc. Draw eight frames of four tiles each. Wait sixteen ticks for the first, then
// nine between frames.
static void skala_animacja_przybycia(void)
{
	u8 a;
	if (skala_odliczanie)
	{
		skala_odliczanie--;
		return;
	}
	skala_odliczanie = 8;
	a = skala_klatka_przybycia;
	if (a == 8)
	{
		skala_klatka_przybycia = 0;
		skala_wilki_stan = 0;
		a = skala_liczba_wilkow;
		MEM(0x8F00 | (u8)(a + 0x1B)) = 1;	// Activate the last slot.
		return;
	}
	kafle_rysuj_2x2(SLOWOK(2DEE, (u8)(a << 1)), MEM16(0x8F19));
	skala_klatka_przybycia++;
}

u8 skala_wilki_automat(void)			// $2D78
{
	switch (skala_wilki_stan)
	{
	case 0: skala_dodaj_wilka(); break;
	case 1: skala_animacja_przybycia(); break;
	}
	return 0;
}

u8 skala_kamienie_aktualizuj(void)		// $2E22  Advance each occupied slot.
{
	u8 b = skala_liczba_wilkow;
	u16 ix = A_skala_sloty;
	for (; b; b--, ix++)
		skala_slot_krok(ix);
	return 0;
}
