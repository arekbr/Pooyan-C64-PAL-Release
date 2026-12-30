// OH, BOY ! in the forest intermission.
// ROM $6822-$68F7
#include "pamiec.h"
#include "procedury.h"

#define X(f)		(f_##f[xi])

static void oh_boy_start(void)		// $683A  State 0
{
	X(stan)++;
	X(a_ul) = 0;
	X(b_ul) = 0;
	X(a) = 0x08;
	X(b) = 0x1E;
	obiekt_ustaw_animacje(T_anim_przerywnik_kod_15_1e);
	X(pred_plus) = 0x18;
}

static void oh_boy_ruch(void)		// $6857  State 1
{
	obiekt_krok_animacji();
	u8 a = X(b_ul);
	if (a < X(pred_plus))
		X(b)--;
	X(b_ul) = (u8)(a - X(pred_plus));
	if (X(b) >= 0x1B)
		return;
	X(stan)++;
	kolejka_wstaw(0x06, 0x13);		// Text $13, OH, BOY !
}

void przerywnik_a_oh_boy_automat(void)	// $6822  Start after the second wolf moves. Slot 7 is at $8b28.
{
	if (!wilk2_stan)
		return;
	xi = OB_WILKI + 3;
	switch (X(stan))
	{
	case 0:
		oh_boy_start();
		break;
	case 1:
		oh_boy_ruch();
		break;
	case 2:
		if (!przerywnik_zabezp_oh_boy_zrobione)
			przerywnik_zabezp_oh_boy_zrobione = 1;
		break;
	default:				// Only three states are defined.
		break;
	}
}
