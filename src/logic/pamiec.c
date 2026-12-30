// Shared object fields, register results and access to the arcade address space.
#include "pamiec.h"
#include "procedury.h"

u8 f_ob[24][NOB];
u8 zaslona;
#ifndef HOST
u8 tlok;
#ifdef ODSTEP_WILKOW
u8 lot_stoi[24];
u8 pas_ile, pas_odlot;
#endif
u8 napisy_ile, napis_lo[NAPISY_N], napis_hi[NAPISY_N], napis_dl[NAPISY_N];
#endif
__zeropage u8 xi, yi;
u8 wy_b, wy_c, wy_d, wy_e, wy_z, wy_cy;
u16 wy_bc, wy_de, wy_hl;

// Each slot starts at $8a80 + 24 * index.
const u8 ob_adr_lo[NOB] = {
	0x80, 0x98, 0xB0, 0xC8, 0xE0, 0xF8, 0x10, 0x28, 0x40, 0x58, 0x70, 0x88,
	0xA0, 0xB8, 0xD0, 0xE8, 0x00, 0x18, 0x30, 0x48, 0x60, 0x78, 0x90, 0xA8};
const u8 ob_adr_hi[NOB] = {
	0x8A, 0x8A, 0x8A, 0x8A, 0x8A, 0x8A, 0x8B, 0x8B, 0x8B, 0x8B, 0x8B, 0x8B,
	0x8B, 0x8B, 0x8B, 0x8B, 0x8C, 0x8C, 0x8C, 0x8C, 0x8C, 0x8C, 0x8C, 0x8C};
// The low byte divided by eight is (16 + 3 * index) modulo 32. The eight unused entries map to
// slot 21, the last special object at $8c78.
const u8 ob_z_lo8[32] = {
	16, 21, 6, 17, 21, 7, 18, 21, 8, 19, 21, 9, 20, 21, 10, 21,
	0, 11, 22, 1, 12, 23, 2, 13, 21, 3, 14, 21, 4, 15, 21, 5};

#ifndef HOST
// The low byte of rom_dane is zero because the linker aligns it to a page. Add the page base to
// the seven low bits of the original address. Keep the shifts in assembly so the two halves of
// the page index survive optimisation.
// tests/tables.c exercises both access methods over 104 data ranges.
__noinline const u8 *romw(u16 a)
{
	return (const u8 *)__asm volatile {
		lda a
		asl
		lda a + 1
		rol
		tax
		lda a
		and #$7f
		clc
		adc rom_bl, x
		sta accu
		lda #>rom_dane
		adc rom_bh, x
		sta accu + 1
	};
}
#endif

static u8 ob_p, ob_i;
#define D3(i)		i, i, i
static const u8 ob_dziel[3 * NOB] = {		// Index by groups of eight bytes.
	D3(0), D3(1), D3(2), D3(3), D3(4), D3(5), D3(6), D3(7), D3(8), D3(9), D3(10), D3(11),
	D3(12), D3(13), D3(14), D3(15), D3(16), D3(17), D3(18), D3(19), D3(20), D3(21), D3(22), D3(23)};
static const u8 ob_razy24[NOB] = {		// Low byte of 24 * index.
	0, 24, 48, 72, 96, 120, 144, 168, 192, 216, 240, 8, 32, 56, 80, 104, 128, 152, 176, 200, 224, 248, 16, 40};

static void ob_poz(u16 adr)		// Split a byte address into a slot and a field.
{
	u16 d = adr - ADR_OB0;
	ob_i = ob_dziel[(u8)(d >> 3)];
	ob_p = (u8)d - ob_razy24[ob_i];
}

u8 bajt_czytaj(u16 adr)
{
	if (adr < 0x8000)
		return R(adr);
	if (adr >= ADR_OB0 && adr < ADR_OB_KONIEC)
	{
		ob_poz(adr);
		return f_ob[ob_p][ob_i];
	}
	return *ZAPIS(adr);
}

void bajt_pisz(u16 adr, u8 v)
{
	if (adr >= ADR_OB0 && adr < ADR_OB_KONIEC)
	{
		ob_poz(adr);
		f_ob[ob_p][ob_i] = v;
	}
	else
		*ZAPIS(adr) = v;
}

void ob_zeruj(u8 i, u8 n)
{
	for (; n; n--, i++)
	{
#ifndef HOST
#pragma unroll(full)
#endif
		for (u8 p = 0; p < 24; p++)
			f_ob[p][i] = 0;
	}
}
