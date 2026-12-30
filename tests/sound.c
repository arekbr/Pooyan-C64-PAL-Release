// Check SID writes for the same mix of tunes, effects and stop commands
// on the host and in the Oscar64 emulator. A pair gives a command and the
// number of idle frames that follow it.
#include <stdio.h>
#include "c64/dzwiek.h"

#ifndef HOST
#pragma region(zeropage, 0x80, 0x100, , , {zeropage})
#pragma stacksize(512)
#endif

static const unsigned char sequence[][2] = {
    {0x12,  1}, {0x14, 20}, {0x03, 40}, {0x27,  0}, {0x15,  0}, {0x16,  0},
    {0x17,  5}, {0x07, 20}, {0x12, 20}, {0x05,  1}, {0x11, 20}, {0x03,  1},
    {0x13,  0}, {0x01,  5}, {0x0d, 20}, {0x13, 20}, {0x44,  1}, {0x83,  0},
    {0x1e,  0}, {0x15,  0}, {0x16,  0}, {0x17,  5}, {0x44, 20}, {0x0a, 20},
    {0x0d, 40}, {0x13, 20}, {0x0b,  0}, {0x93,  1}, {0x0b, 40}, {0x92,  0},
    {0x07, 40}, {0x04,  0}, {0x10,  0}, {0x03, 20}, {0x80,  5}, {0x0e,  0},
    {0x19,  0}, {0x15,  0}, {0x16,  0}, {0x17, 20}, {0x0b, 40}, {0x88, 40},
    {0x02,  5}, {0x1b,  0}, {0x15,  0}, {0x16,  0}, {0x17, 40}, {0x07, 20},
    {0x09,  1}, {0x0b,  5}, {0x05, 20}, {0x11, 20}, {0x14, 40}, {0x28,  0},
    {0x15,  0}, {0x16,  0}, {0x17,  5}, {0x08,  5}, {0x09, 40}, {0x0b,  0},
    {0x13,  5}, {0x1c,  0}, {0x15,  0}, {0x16,  0}, {0x17,  0}, {0x0b, 20},
    {0x0c, 40}, {0x10,  0}, {0x01,  5}, {0x0f,  5}, {0x0b,  1}, {0x0b,  5},
    {0x88,  5}, {0x04,  0}, {0x00,  1}, {0x08,  5}, {0x06, 20}, {0x04,  0},
};

static unsigned short checksum;

void host_sid(unsigned reg, unsigned char value)
{
    checksum = (unsigned short)((checksum << 1) | (checksum >> 15));
    checksum = (unsigned short)(checksum + (unsigned char)reg * 3 + value);
}

int main(void)
{
    dzwiek_init();
    for (unsigned i = 0; i < sizeof(sequence) / sizeof(sequence[0]); ++i)
    {
        dzwiek_polecenie(sequence[i][0]);
        for (unsigned j = 0; j <= sequence[i][1]; ++j)
            dzwiek_klatka();
    }
#ifdef EXTRA_WRITE
    host_sid(0, 1);
#endif
    printf("SID checksum %u, expected 57455\n", (unsigned)checksum);
    return checksum != 57455u;
}
