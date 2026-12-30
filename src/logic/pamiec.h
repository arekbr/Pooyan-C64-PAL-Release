// Arcade memory access for the game and host tests.
// Script pointers and object links retain their arcade addresses. Resolve an address only at the
// point of access.
//
// MEM(a) names a byte in ordinary RAM. ZAPIS(a) gives a pointer and MEM16(a) reads a
// little-endian word. The A_ names in ram.h denote the addresses themselves.
// Use the field arrays for objects and the sprzet_* functions for hardware ports ($a000-$a187).
//
// R(a) reads a data byte. ROMW(a) points into one contiguous record. TABK and TABN use a fixed
// base and an eight-bit offset.
// SLOWOK takes a byte offset, twice the word index modulo 256.
//
// Object records occupy $8a80 through $8cbf. Each is 24 bytes long. The C64 keeps the same field
// of every record together so an eight-bit index selects a slot.
// The shared variables xi and yi take the place of IX and IY. A callee can change either index.
// Use bajt_czytaj and bajt_pisz when a copy may cross into the object area.
#ifndef PAMIEC_H
#define PAMIEC_H

typedef unsigned char u8;
typedef unsigned short u16;
typedef signed char s8;

// Adding $8900 with 16-bit wrap maps $8000-$94ff to $0900-$1dff. Only the high byte changes. The
// unused three pages at $1a00 are available to the background driver.
// The linker regions live in src/main.c. tools/layout.py checks each build.
#ifdef HOST
extern u8 pamiec[0x10000];		// Host image of the address space.
u8 *mem_host(u16 a);			// Reject an object or a device address.
const u8 *rom_host(u16 a);		// Reject a gap between data records.
#define MEM(a)		(*mem_host(a))
#define ZAPIS(a)	(mem_host((u16)(a)))
#else
#define RAM_OFF		0x8900
#define MEM(a)		(*(u8 *)((a) + RAM_OFF))
#define ZAPIS(a)	((u8 *)((u16)((u16)(a) + RAM_OFF)))
#endif
#define MEM16(a)	((u16)MEM(a) | ((u16)MEM((a) + 1) << 8))

// The table uses 128-byte pages. Add the seven low bits to the base from rom_bl and rom_bh. A
// record crossing a page boundary remains contiguous in rom_dane.
// K_HHHH gives the packed offset of the byte at $HHHH.
#include "rom_dane.h"
#ifdef HOST
#define R(a)		(*rom_host((u16)(a)))
#define ROMW(a)		(rom_host((u16)(a)))
#define TABK(h, i)	(R(0x##h + (u8)(i)))
#define TABN(n, i)	(R(T_##n + (u8)(i)))
#define SLOWOK(h, i2)	((u16)R(0x##h + (u8)(i2)) | ((u16)R(0x##h + 1 + (u8)(i2)) << 8))
#else
const u8 *romw(u16 a);		// The assembly routine in pamiec.c handles computed addresses.
#define ROMW(a)		(romw((u16)(a)))
#define R(a)		(*romw((u16)(a)))
#define TABK(h, i)	(rom_dane[K_##h + (u8)(i)])
#define TABN(n, i)	(rom_dane[K_##n + (u8)(i)])
#define SLOWOK(h, i2)	((u16)rom_dane[K_##h + (u8)(i2)] | ((u16)rom_dane[K_##h + 1 + (u8)(i2)] << 8))
#endif
#define SLOWO_R(a)	((u16)R(a) | ((u16)R((u16)(a) + 1) << 8))	// Little-endian table word.
#define TABR(b, i)	(MEM((b) + (u8)(i)))				// RAM table with an eight-bit offset.

// Object slots
#define NOB		24
#define ADR_OB0		0x8A80
#define ADR_OB_KONIEC	0x8CC0		// First address past the last object.
#define OB_MAMA		0		// $8A80  Basket, held meat and two basket pieces.
#define OB_WILKI	4		// Six wolves at $8ae0.
#define OB_BALONY	10		// Five balloons at $8b70.
#define OB_POCISKI	15		// Three enemy shots at $8be8.
#define OB_SPECJALNE	18		// Four special objects at $8c30.
#define OB_RZUCANE	19		// Last three special slots at $8c48.
#define OB_STRZALY	22		// Arrows or meat at $8c90 and $8ca8.

extern u8 f_ob[24][NOB];		// Field first, then slot.
#ifdef HOST
#define __zeropage
#endif
#ifndef HOST
// Queue whole strings for the background driver. A column at a time would make short captions
// appear letter by letter.
#define NAPISY_N	8
extern u8 napisy_ile, napis_lo[NAPISY_N], napis_hi[NAPISY_N], napis_dl[NAPISY_N];
#endif
#ifndef HOST
extern u8 tlok;			// When the renderer falls behind, alternate some collision checks.
#endif
#ifndef HOST
#define ODSTEP_WILKOW		// Limit the number of wolves sharing a scanline.
#ifndef ODSTEP_LINII
#define ODSTEP_LINII	20
#endif
// Count characters within two cells of the launch line, including the waiting wolf. The N limits
// apply to rising balloons and the P limits to the cliff.
#ifndef START_N
#define START_N		3
#define START_P		6
#define WEJSCIE_N	7
#define WEJSCIE_P	8
#endif
extern u8 pas_ile, pas_odlot;	// Number on the launch line and a flag for takeoff.
extern u8 lot_stoi[24];		// Per slot, 1 holds a pair in flight and 2 delays takeoff.
#endif
extern u8 zaslona;		// Number of steps to keep the picture hidden during a scene change.
#define ZASLONA_KROKI	6	// Cover the gap between the wipe and the redraw.
extern __zeropage u8 xi, yi;			// IX and IY as slot indices.
extern const u8 ob_adr_lo[NOB], ob_adr_hi[NOB];	// Original address of each slot.
extern const u8 ob_z_lo8[32];		// The low byte alone identifies each valid slot.
#define OB_Z_LO(lo)	(ob_z_lo8[(u8)(lo) >> 3])
#define OBP(p, i)	(f_ob[p][i])						// Field p of slot i.
#define OBA(a)		(f_ob[((a) - ADR_OB0) % 24][((a) - ADR_OB0) / 24])	// Constant address in an object record.

// Field order in an arcade record. The meaning of fields 18 to 23 depends on the object type.
#define f_aktywny	(f_ob[0])
#define f_zawieszony	(f_ob[1])
#define f_stan		(f_ob[2])
#define f_a_ul		(f_ob[3])
#define f_a		(f_ob[4])
#define f_b_ul		(f_ob[5])
#define f_b		(f_ob[6])
#define f_typ		(f_ob[7])
#define f_flagi		(f_ob[8])
#define f_pred_plus	(f_ob[9])
#define f_pred_minus	(f_ob[10])
#define f_spec		(f_ob[11])
#define f_anim_lo	(f_ob[12])
#define f_anim_hi	(f_ob[13])
#define f_anim_licz	(f_ob[14])
#define f_kod		(f_ob[15])
#define f_atr		(f_ob[16])
#define f_licznik	(f_ob[17])
#define f_z18		(f_ob[18])
#define f_z19		(f_ob[19])
#define f_z20		(f_ob[20])
#define f_z21		(f_ob[21])
#define f_z22		(f_ob[22])
#define f_z23		(f_ob[23])

// Slower, general access for byte loops that cross object boundaries.
u8 bajt_czytaj(u16 adr);
void bajt_pisz(u16 adr, u8 v);
void ob_zeruj(u8 i, u8 n);		// Clear n complete slots starting at i.

// Named addresses and accessors.
#include "ram.h"

// Include the bank macros after resident declarations and before procedury.h. tools/banks.py uses
// src/c64/banki.tsv to route calls through resident wrappers.
#if !defined(HOST) && defined(BANKI)
#include "banki_gen.h"
#endif

#pragma compile("pamiec.c")
#endif
