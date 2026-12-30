// Collision and event queue tests. Use arcade addresses to set up each case.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pamiec.h"
#include "procedury.h"
#include "rom_test.h"

u8 pamiec[0x10000];

u8 *mem_host(u16 a)
{
    if (a < 0x8000 || a >= 0x9500 || (a >= ADR_OB0 && a < ADR_OB_KONIEC))
    {
        fprintf(stderr, "Invalid RAM address $%04x\n", (unsigned)a);
        exit(2);
    }
    return pamiec + a;
}

const u8 *rom_host(u16 a)
{
    for (int i = 0; i < ROM_TEST_ZAKRESOW; ++i)
    {
        if (a < rom_test_od[i])
            break;
        if (a <= rom_test_do[i])
        {
            unsigned page = a >> 7;
            u16 base = (rom_bh[page] << 8) | rom_bl[page];
            u16 offset = base + (a & 127);
            if (offset >= ROM_DANE_DL)
                break;
            return rom_dane + offset;
        }
    }
    fprintf(stderr, "Invalid table address $%04x\n", (unsigned)a);
    exit(2);
}

u8 sprzet_wejscie(u8 port)
{
    return port == 4 ? 0x7b : 0xff;
}

void sprzet_dzwiek(u8 command) { (void)command; }
void sprzet_zatrzask(u8 port, u8 bit) { (void)port; (void)bit; }

static int failures;
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: %s\n", __func__, __LINE__, #condition); failures++; \
} } while (0)

static void reset(void)
{
    memset(pamiec + 0x8000, 0, 0x1500);
    memset(f_ob, 0, sizeof f_ob);
    memset(pamiec + 0x88c0, 0xff, 64);
    kolejka_zapis = kolejka_odczyt = 0xc0;
    dzwiek_kolejka_zapis = dzwiek_kolejka_odczyt = 0x43;
    odwroc_ekran_flaga = 1;
    tryb_gry = 1;
}

static void target(u8 slot, u8 type)
{
    f_aktywny[slot] = 1;
    f_stan[slot] = 5;
    f_z20[slot] = 7;
    MEM(0x8840 + 4 * slot) = 100;
    MEM(0x8842 + 4 * slot) = 80;
    f_aktywny[OB_STRZALY] = type;
    MEM(0x8848) = 106;
    MEM(0x884a) = 80;
}

static void last_balloon(int present)
{
    reset();
    target(OB_WILKI, 3);
    if (present)
        f_z20[OB_POCISKI - 1] = 7;
    f_z20[OB_POCISKI] = 7;
    f_pred_minus[OB_POCISKI] = 23;
    kolizje_krok();
    CHECK(f_stan[OB_WILKI] == 8);
    CHECK(f_flagi[OB_POCISKI - 1] == present);
    CHECK(f_flagi[OB_POCISKI] == 0 && f_pred_minus[OB_POCISKI] == 23);
}

static void wolf_shield(u8 wolf)
{
    reset();
    numer_rundy = 1;
    target(OB_BALONY, 1);
    f_aktywny[wolf] = 1;
    f_z20[wolf] = 7;
    f_z22[wolf] = 0x41;
    kolizje_krok();
    CHECK(f_stan[OB_BALONY] == 5 && f_z22[wolf] == 0x51);
    CHECK(!f_aktywny[OB_STRZALY]);
}

static void inactive_arrow(void)
{
    reset();
    target(OB_POCISKI, 0);
    MEM(0x8848) = 105;
    kolizje_krok();
    CHECK(f_aktywny[OB_POCISKI] && !MEM(0x8d1b));
    f_aktywny[OB_STRZALY] = 1;
    kolizje_krok();
    CHECK(!f_aktywny[OB_POCISKI] && MEM(0x8d1b));
}

static void bonus_target(void)
{
    reset();
    faza_bonusu = 1;
    target(OB_POCISKI, 0);
    strzaly_vs_cele();
    CHECK(f_aktywny[OB_POCISKI] && !licznik_trafien_bonusu);
    f_aktywny[OB_STRZALY] = 1;
    strzaly_vs_cele();
    CHECK(!f_aktywny[OB_POCISKI] && licznik_trafien_bonusu == 1);
}

static void full_queue(void)
{
    reset();
    for (int i = 0; i < 32; ++i)
        kolejka_wstaw(8, i);
    kolejka_wstaw(8, 99);
    for (int i = 0; i < 32; ++i)
    {
        CHECK(MEM(0x88c1 + 2 * i) == i);
        CHECK(petla_glowna() == 1);
    }
    CHECK(kolejka_odczyt == 0xc0 && petla_glowna() == 0);
}

int main(void)
{
    last_balloon(1);
    last_balloon(0);
    wolf_shield(OB_WILKI);
    wolf_shield(OB_BALONY - 1);
    inactive_arrow();
    bonus_target();
    full_queue();
    printf("Collisions and event queue: %d failures\n", failures);
    return failures != 0;
}
