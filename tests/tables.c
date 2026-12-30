// Check indexed reads and sequential pointers on the 6502. With SKIP_BYTE
// only the indexed checksum should fail, even across a 128-byte boundary.
#include <stdio.h>
#include "logic/pamiec.h"
#include "rom_test.h"

int main(void)
{
	u16 suma = 0, suma_w = 0;
	unsigned long n = 0;
	for (u8 z = 0; z < ROM_TEST_ZAKRESOW; z++)
	{
		u16 a = rom_test_od[z];
		const u8 *p = ROMW(a);
		for (;;)
		{
#ifdef SKIP_BYTE
			if (a != 0x3B47)
#endif
			suma = suma * 3 + (R(a) ^ (u8)a);
			suma_w = suma_w * 3 + (*p++ ^ (u8)a);
			n++;
			if (a == rom_test_do[z])
				break;
			a++;
		}
	}
	printf("%lu bytes in %u ranges, R %u, ROMW %u, expected %u\n", n, ROM_TEST_ZAKRESOW, suma, suma_w, ROM_TEST_SUMA);
	return (suma == ROM_TEST_SUMA && suma_w == ROM_TEST_SUMA) ? 0 : 1;
}
