// State 0 clears the screen and prepares the high score panel.
// ROM $072D-$0898
#include "pamiec.h"
#include "procedury.h"

void stan0_high_score(void)			// $072D  The wipe takes 32 steps before attract mode starts.
{
	if (!wymaz_ekran_krok(0x20))		// Z stays clear during the wipe.
		return;
	tryb_gry = 0;
	stan_gry = 1;
	podstan_gry = 0;
	ustaw_kolory_kolumn(T_kolory_high_score_i_push_start);	// BC = $0779
	kolejka_wstaw(6, 4);			// Text $04, HIGH SCORE.
	kolejka_wstaw(5, 0);			// Player one.
	kolejka_wstaw(5, 2);			// High score.
	atrakcja_podstan = 0;
}

u8 ustaw_kolory_kolumn(u16 bc)			// $075D  Fill 31 columns of 30 cells from the colour table at BC.
{
	const u8 *p = ROMW(bc);			// One contiguous 32-byte table.
	for (u8 k = 0; k < 31; k++)
	{
		u8 *d = ZAPIS(0x8040 + k);
		u8 v = p[k];
		for (u8 w = 0; w < 30; w++)
		{
			*d = v;
			d += 0x20;
		}
	}
	wy_bc = bc + 31;			// The final comparison leaves BC at table + 31, Z set and carry clear.
	wy_c = (u8)(bc + 31);
	wy_z = 1;
	wy_cy = 0;
	return 0x1F;				// State 2 uses this value at $0cae.
}
