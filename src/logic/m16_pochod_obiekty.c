// Parade objects in states $11 through $14. Dispatch at $2c50.
// ROM $2C3F-$2D77
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])

static void pochod_przelacz_w_skok(void)	// $2C85  Start animation $2ca7 and jump script $2d00.
{
	if (X(stan) != 0x11)
		return;
	X(stan) = 0x12;
	obiekt_ustaw_animacje(0x2CA7);
	X(z22) = 0x00;			// Low byte of $2d00.
	X(z23) = 0x2D;
	X(z21) = 0;
}

u8 pochod_stan11_marsz(void)		// $2C58  At B >= $12 move all waiting objects from $11 to $12 and play the sound.
{
	obiekt_krok_animacji();
	u8 a = (u8)(X(b_ul) + X(pred_plus));
	if (a < X(b_ul))			// Carry from adding the speed.
		X(b)++;
	X(b_ul) = a;
	if (X(b) < 0x12)
		return 0;
	xi = OB_WILKI;
	for (u8 b = 0x11; b; b--)
	{
		pochod_przelacz_w_skok();
		xi++;
	}
	zagraj_efekt_12();
	return 1;
}

static void pochod_stan12_skok(void)	// $2CB3  Read the next jump offset at the pointer in fields 22 and 23.
{
	obiekt_krok_animacji();
	u16 hl = X(z22) | ((u16)X(z23) << 8);
	u8 a = R(hl);
	while (a == 0xFF)			// Mark the change of sign in field 21.
	{
		X(z21) = a;
		hl++;
		a = R(hl);
	}
	if (a == 0x88)				// Switch to state $13 and animation $2d5d. Wait $20 ticks.
	{
		X(stan)++;
		obiekt_ustaw_animacje(0x2D5D);
		X(licznik) = 0x20;
		return;
	}
	hl++;
	X(z22) = (u8)hl;
	X(z23) = (u8)(hl >> 8);
	if (X(z21) & 1)				// Add the offset to A.
	{
		u8 n = (u8)(a + X(a_ul));
		if (n < a)
			X(a)++;
		X(a_ul) = n;
	}
	else					// Subtract the offset from A.
	{
		u8 w = X(a_ul);
		if (w < a)
			X(a)--;
		X(a_ul) = (u8)(w - a);
	}
}

static u8 pochod_stan13_marsz(void)	// $2D24  Advance to state $14 when B reaches $19.
{
	obiekt_krok_animacji();
	u8 a = (u8)(X(b_ul) + X(pred_plus));
	if (a < X(b_ul))
		X(b)++;
	X(b_ul) = a;
	if (X(b) < 0x19)
		return 0;
	X(stan)++;
	X(b_ul) = 0;
	X(b) = 0;
	X(z22) = 0;			// Change only the low byte of the script pointer at $2d45.
	return 1;
}

u8 pochod_obiekt_krok(void)		// $2C3F  A return value of 1 ends the caller's loop.
{
	if (!((X(aktywny) | X(zawieszony)) & 1))
		return 0;
	u8 s = (u8)((X(stan) & 0x1F) - 0x11);
	if ((X(stan) & 0x1F) < 0x11)		// Ignore wolf states.
		return 0;
	switch (s)
	{
	case 0:
		return pochod_stan11_marsz();
	case 1:
		pochod_stan12_skok();
		return 0;
	case 2:
		return pochod_stan13_marsz();
	case 3:					// $2D4A  Clear the scoring demo delay.
		demo_punktacja_zwloka = 0;
		return 1;
	}
	return 0;
}

void skala_wejscie_fazy_parzystej(void)	// $2D66  Even phase of the round.
{
	if (mama_trafiona)
		return;
	if (liczba_swinek_zabranych == 2)
		return;
	skala_wilki_automat();
	skala_kamienie_aktualizuj();
}
