// Idle state and the credit display.
// ROM $0E53-$0E63
#include "pamiec.h"
#include "procedury.h"

void stan4_pusty(void)			// $0E53  Empty state.
{
}

void pokaz_kredyty_lub_free_play(void)	// $0E54  Command 7 updates credits. Coin setting $0f adds the FREE PLAY text.
{
	kolejka_wstaw(0x07, 0x01);
	if (przelicznik_coin1 == 0x0F)
		kolejka_wstaw(0x06, 0x06);
}
