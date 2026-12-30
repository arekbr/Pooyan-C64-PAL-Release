// Coin and credit handling. Free play skips the mechanical counters.
// ROM $59E8-$5AE3
#include "pamiec.h"
#include "procedury.h"

static void kredyty_dolicz(u8 a)			// $5A8C  Cap the credit count at 99 and queue event 7.
{
	u8 k = kredyty + a;
	if (k >= 0x63)
		k = 0x63;
	kredyty = k;
	kolejka_wstaw(0x07, 0x01);
}

// Each input has three bytes of history, accumulated coins and conversion rate. Shift one bit of
// IN0 into the history.
static void moneta(u16 h, u16 im, u8 bit)
{
	u8 hist, akum, przel, c;
	hist = *ZAPIS(h);
	hist = (u8)(hist << 1) | bit;
	*ZAPIS(h) = hist;
	if ((hist & 0x07) != 0x01)
		return;				// The low bits 001 mark a rising edge.
	zagraj_efekt_0b_natychmiast();
	(*ZAPIS(im))++;
	akum = *ZAPIS(h + 1) + 0x10;
	*ZAPIS(h + 1) = akum;
	przel = *ZAPIS(h + 2);
	if (przel >= akum)
		return;				// Return if subtraction needs no borrow.
	akum += (u8)-(u8)((przel & 0xF0) + 0x10);
	*ZAPIS(h + 1) = akum;
	c = przel & 0x0F;			// The low nibble sets the credit award. $f means 99.
	kredyty_dolicz(c == 0x0F ? 0x63 : c);
}

void moneta_service(void)			// $5A06  Service input on IN0 bit 2 adds one credit.
{
	u8 h = *ZAPIS(0x8829);
	h = (u8)(h << 1) | ((wejscie_in0 >> 2) & 1);
	*ZAPIS(0x8829) = h;
	if ((h & 0x07) != 0x01)
		return;
	zagraj_efekt_0b_natychmiast();
	kredyty_dolicz(1);
}

void moneta_2(void)				// $5A1F  Coin 2 uses IN0 bit 1, three bytes at $882d and the counter at $8826.
{
	moneta(0x882D, 0x8826, (wejscie_in0 >> 1) & 1);
}

void moneta_1(void)				// $5A56  Coin 1 uses IN0 bit 0, three bytes at $882a and the counter at $8824.
{
	moneta(0x882A, 0x8824, wejscie_in0 & 1);
}

static void impuls_licznika(u16 imp, u8 n)	// A pulse lasts $30 ticks. Drop the latch halfway through.
{
	u8 t;
	if (!*ZAPIS(imp))
		return;
	t = *ZAPIS(imp + 1);
	if (!t)
	{
		*ZAPIS(imp + 1) = 0x30;
		sprzet_zatrzask(n, 1);
		return;
	}
	t--;
	*ZAPIS(imp + 1) = t;
	if (!t)
		(*ZAPIS(imp))--;
	else if (t == 0x18)
		sprzet_zatrzask(n, 0);
}

void licznik_monet1_impuls(void)		// $5A9C  Pulse count at $8824, timer at $8825, latch at $a183.
{
	impuls_licznika(0x8824, 3);
}

void licznik_monet2_impuls(void)		// $5AC0  Pulse count at $8826, timer at $8827, latch at $a184.
{
	impuls_licznika(0x8826, 4);
}

void nmi_monety(void)				// $59E8  Free play on either input bypasses both counters.
{
	if (przelicznik_coin1 == 0x0F || przelicznik_coin2 == 0x0F)
		return;
	moneta_service();
	moneta_1();
	moneta_2();
	licznik_monet1_impuls();
	licznik_monet2_impuls();
}
