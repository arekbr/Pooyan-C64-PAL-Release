// Feed the same 400 frames to all three sprite plan buffers in turn.
// Slot zero covers every entry in the Y table during the first 256 frames.
#include <stdio.h>
#include "logic/pamiec.h"
#include "c64/sprajty_gry.h"

#pragma region(main, 0x1e00, 0x6000, , , {code, data})
#pragma region(main2, 0x8000, 0xc000, , , {bss, heap, stack})
#pragma heapsize(0)
#pragma section(gora, 0)
#pragma region(gora, 0x6000, 0x8000, , , {gora})

extern u8 plan_y[], plan_x[], plan_obraz[], plan_kolor[], plan_mc[], plan_linia[];

#define FRAMES 400

static unsigned seed = 12345;

static __noinline u8 random_byte(void)
{
	seed = seed * 25173u + 13849u;
	return (u8)(seed >> 8);
}

static __noinline void byte_hex(u8 v)
{
	static const char digits[] = "0123456789abcdef";
	putchar(digits[v >> 4]);
	putchar(digits[v & 15]);
}

static __noinline void hex(const u8 *p, u8 n)
{
	for (u8 i = 0; i < n; i++)
		byte_hex(p[i]);
	putchar(' ');
}

static const u8 attributes[8] = {0x40, 0x44, 0x80, 0xC0, 0x4A, 0x84, 0x47, 0x00};

static __noinline void fill_sprites(unsigned k)
{
	u8 *a = ZAPIS(0x8840);
	for (u8 i = 0; i < 24; i++)
	{
		u8 r = random_byte(), x, code, attr, y;
		if ((r & 7) == 0)
		{
			x = 0xF8; y = 0xF8; code = random_byte(); attr = random_byte();
		}
		else if ((r & 7) == 1)
		{
			x = random_byte(); y = random_byte(); code = 0; attr = 0;
		}
		else
		{
			x = random_byte();
			code = random_byte();
			if (r & 0x80)
				code &= 0x3F;
			attr = attributes[(r >> 3) & 7];
			if ((r & 0x78) == 0x78)
				attr = random_byte();
			y = random_byte();
			if (r & 0x40)
				y = 16 + (y & 0x7F);
		}
		if (i == 0 && k < 256)
		{
			x = (u8)k; code = 0x21; attr = 0x40; y = 100;
		}
#ifdef MOVE_ONE_SPRITE
		if (i == 5 && k == 300)
			x++;
#endif
		a[4 * i] = y; a[4 * i + 1] = attr; a[4 * i + 2] = x; a[4 * i + 3] = code;
	}
}

static __noinline void dump_plan(void)
{
	u8 b = spr_praca, n = b + 8;
	printf("K ");
	for (u8 i = 0; i < 8; i++)
	{
		byte_hex(plan_x[b + i]);
		byte_hex(plan_y[b + i]);
	}
	putchar(' ');
	hex(plan_mc + b + 7, 1);
	hex(plan_kolor + b, 8);
	hex(plan_obraz + b, 8);
	for (; n < b + 25 && plan_linia[n] != 251; n++)
	{
		byte_hex(plan_linia[n]);
		putchar(':');
		byte_hex(plan_kolor[n]);
		byte_hex(plan_x[n]);
		byte_hex(plan_y[n]);
		byte_hex(plan_obraz[n]);
		byte_hex(plan_mc[n]);
		putchar(' ');
	}
	printf("%u\n", n == b + 25);
	spr_praca = b == 64 ? 0 : b + 32;
}

int main(void)
{
	sprajty_init();
	for (unsigned k = 0; k < FRAMES; k++)
	{
		fill_sprites(k);
		sprajty_klatka();
		dump_plan();
	}
	printf("MISSING %u DROPPED %u\n", spr_brak_wariantu, spr_zgubione);
	return 0;
}
