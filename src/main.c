// Pooyan for the PAL Commodore 64
// Original arcade game (C) Konami 1982.
// Built with Oscar64 by drmortalwombat and contributors.

#include <c64/vic.h>
#include <c64/memmap.h>

// Link the small free areas before the resident region. Leave the KERNAL
// vectors at $0314-$0319 alone. The cartridge runs with $01 set to $37.
#pragma section(tlo_ram, 0, , , bss)
#pragma section(bss_c4, 0, , , bss)
#pragma region(bss_c4, 0xc400, 0xc800, , , {bss_c4, tlo_ram})
#pragma section(bss_dziura, 0, , , bss)
#pragma region(bss_dziura, 0x1a00, 0x1d00, , , {bss_dziura, tlo_ram})
#pragma section(bss_02, 0, , , bss)
#pragma region(bss_02, 0x0200, 0x0314, , , {bss_02, tlo_ram})
#pragma region(bss_03, 0x031a, 0x0400, , , {bss_02, tlo_ram})
#pragma section(bss_io, 0, , , bss)
#pragma region(bss_io, 0xd800, 0xe000, , , {bss_io})

#pragma region(main, 0x1e00, 0x8000, , , {code, data, bss, heap, tlo_ram})
#pragma region(zeropage, 0x80, 0x100, , , {zeropage})
#pragma region(stos, 0x0400, 0x0800, , , {stack})
#pragma stacksize(1024)
#pragma heapsize(0)

#pragma section(bkod1, 0)
#pragma section(bdane1, 0)
#pragma region(bank1, 0x8000, 0xc000, , 1, {bkod1, bdane1})
#pragma section(bkod2, 0)
#pragma section(bdane2, 0)
#pragma region(bank2, 0x8000, 0xc000, , 2, {bkod2, bdane2})
#pragma section(bkod3, 0)
#pragma section(bdane3, 0)
#pragma region(bank3, 0x8000, 0xc000, , 3, {bkod3, bdane3})
#pragma section(bkod4, 0)
#pragma section(bdane4, 0)
#pragma region(bank4, 0x8000, 0xc000, , 4, {bkod4, bdane4})
#pragma section(tlo_kod, 0)
#pragma section(tlo_stale, 0)
// Keep the title separate so the per-frame code stays on its original pages.
#pragma section(title_code, 0)
#pragma section(title_data, 0)
#pragma region(bank5, 0x8000, 0xc000, , 5, {tlo_kod, tlo_stale, title_code, title_data})
#pragma section(tlo_kod_init, 0)
#pragma section(tlo_sceny, 0)
#pragma region(bank6, 0x8000, 0xc000, , 6, {tlo_kod_init, tlo_sceny})
#pragma section(bkod8, 0)
#pragma section(bdane8, 0)
#pragma region(bank8, 0x8000, 0xc000, , 8, {bkod8, bdane8})
#pragma section(tlo_kod_licz, 0)
#pragma section(tlo_licz, 0)
#pragma region(bank7, 0x8000, 0xc000, , 7, {tlo_kod_licz, tlo_licz})

#include "logic/pamiec.h"
#include "logic/procedury.h"
#include "banki_lista.h"
#include "c64/banki.h"
#include "c64/sprzet.h"
#include "c64/petla.h"

int main(void)
{
    petla_start();
    return 0;
}
