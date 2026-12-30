// Forest intermission. The three piglets move as a group, followed by the wolves.
// ROM $64FB-$66F0
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])
#define LICZNIK_FAZ	MEM(0x892C)	// Bit 0 selects walking frames $03 and $09.
#define OB_SWINKA	21		// $8C78

static void swinka_utworz(void)		// $6523  Draw a piglet in slot xi with code $03 and attribute $c0.
{
	if ((X(aktywny) | X(zawieszony)) & 1)
		return;
	X(aktywny) = 1;
	X(a_ul) = 0;
	X(b_ul) = 0;
	X(a) = 0x15;
	X(b) = przerywnik_odliczanie_a;
	przerywnik_odliczanie_a -= 2;
	X(kod) = 3;
	X(atr) = 0xC0;
	X(flagi) = 0x30;
	X(pred_plus) = 0xF0;
	kolejka_wstaw(0x06, 0x11);		// Text $11, (C) KONAMI 1982.
	if (numer_rundy == 0)
		kolejka_wstaw(0x06, 0x07);	// Text $07, ONE DAY IN THE FOREST.
}

static void swinki_start(void)		// $6505  State 0
{
	przerywnik_odliczanie_a = 0x1C;
	przerywnik_migotanie_i_flaga = 8;
	for (u8 b = 3; b; b--)
	{
		swinka_utworz();
		X(stan)++;
		xi--;
	}
	zagraj_utwor_04();
}

static void swinki_animacja(void)	// $65D5  Select all three frames from the phase bit.
{
	mama_ustaw_sprajty_petla(3, 0xFFE8, (LICZNIK_FAZ & 1) ? T_tab_przerywnik_a_kod_b : T_tab_przerywnik_a_kod_a);
}

static void swinki_test_celu(void)	// $65EA  When the leader reaches B < $0c, put the entire group in state 2.
{
	xi = OB_SWINKA;
	if (X(b) >= 0x0C)
		return;
	for (u8 i = 0; i < 3; i++)
	{
		f_atr[xi - i] = 0x40;
		f_pred_plus[xi - i] = 0x18;
		f_stan[xi - i] = 2;
	}
	przerywnik_wilki_zezwolenie = 2;
	przerywnik_wilk_odliczanie = 2;
}

static void swinki_marsz(void)		// $6566  State 1
{
	if (przerywnik_zwloka_marszu)
	{
		przerywnik_zwloka_marszu--;
		return;
	}
	LICZNIK_FAZ++;
	u8 a, c;
	if (!(LICZNIK_FAZ & 1))		// Step forwards along A.
	{
		przerywnik_zwloka_marszu = 6;
		a = (u8)(X(a_ul) + X(flagi));
		if (a < X(a_ul))
		{
			f_a[xi]++;
			f_a[xi - 1]++;
			f_a[xi - 2]++;
		}
		f_a_ul[xi] = a;
		f_a_ul[xi - 1] = a;
		f_a_ul[xi - 2] = a;
		swinki_test_celu();
		return;
	}
	przerywnik_zwloka_marszu = 0x0C;	// Step back along A and B.
	a = X(a_ul);
	c = X(flagi);
	if (a < c)
	{
		f_a[xi]--;
		f_a[xi - 1]--;
		f_a[xi - 2]--;
	}
	a = (u8)(a - c);
	f_a_ul[xi] = a;
	f_a_ul[xi - 1] = a;
	f_a_ul[xi - 2] = a;
	a = X(b_ul);
	c = X(pred_plus);
	u8 pozyczka = a < c;
	a = (u8)(a - c);
	f_b_ul[xi] = a;
	f_b_ul[xi - 1] = a;
	f_b_ul[xi - 2] = a;
	if (pozyczka)
	{
		a = X(b) - 1;
		f_b[xi] = a;
		a -= 2;
		f_b[xi - 1] = a;
		a -= 2;
		f_b[xi - 2] = a;
	}
	swinki_animacja();
}

static void swinka_odlot_krok(void)	// $667C
{
	if (X(zawieszony))
		return;
	u8 a = (u8)(X(b_ul) + X(pred_plus));
	if (a < X(b_ul))
		X(b)++;
	X(b_ul) = a;
	if (X(b) < 0x1D)
		return;
	X(zawieszony) = 2;			// Off screen.
	X(a) = 0;
	X(b) = 0;
}

static void swinki_migotanie(void)	// $66A1  Change the sprite codes every eight ticks in state 2.
{
	if (--przerywnik_migotanie_i_flaga)
		return;
	przerywnik_migotanie_i_flaga = 8;
	LICZNIK_FAZ++;
	swinki_animacja();
}

static void swinki_odlot(void)		// $6666  State 2
{
	for (u8 b = 3; b; b--)
	{
		swinka_odlot_krok();
		xi--;
	}
	xi = OB_SWINKA;
	swinki_migotanie();
}

void przerywnik_a_swinki_automat(void)	// $64FB  Dispatch on field 2 of the record at $8c78. Start, march and leave.
{
	switch (X(stan))
	{
	case 0:
		swinki_start();
		break;
	case 1:
		swinki_marsz();
		break;
	case 2:
		swinki_odlot();
		break;
	default:				// Only three states are defined.
		break;
	}
}

// Intermission wolves
void przerywnik_a_wilki_krok(void)	// $66C5  The first wolf occupies $8ae0. Update all three in m27.
{
	for (u8 b = 3; b; b--)
	{
		przerywnik_a_wilk_automat();
		xi++;
	}
	if (!f_stan[OB_WILKI])			// First wolf's state.
		return;
	if (przerywnik_liczba_par)
	{
		przerywnik_liczba_par--;
		return;
	}
	przerywnik_liczba_par = 0x10;
	przerywnik_zwloka_marszu++;		// Bit 0 flashes the call for help.
	if (przerywnik_zwloka_marszu & 1)
		kolejka_wstaw(0x06, 0x12);	// Text $12, MAMA HELP !
	else
		kolejka_wstaw(0x06, 0x92);	// Bit 7 erases the same text.
}
