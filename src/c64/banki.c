// Keep the wrappers in RAM. Inlining code that reads banked data could move the read past the
// restoration of the caller's bank.
#include "banki.h"
#include "sprajty_gry.h"
#include "dzwiek.h"
#ifdef JEST_TLO
#include "tlo.h"
#endif

__zeropage volatile unsigned char bank_biezacy;

#pragma optimize(push)
#pragma optimize(noinline)

__interrupt void b_dzwiek_klatka(void)
{
	unsigned char p = bank_biezacy;
	BANK_USTAW(BANK_DZWIEK);
	dzwiek_klatka();
	BANK_USTAW(p);
}

__noinline void b_sprajty_init(void)
{
	unsigned char p = bank_biezacy;
	BANK_USTAW(BANK_SPRAJTY);
	sprajty_init();
	BANK_USTAW(p);
}

__noinline void b_sprajty_klatka(void)
{
	unsigned char p = bank_biezacy;
	BANK_USTAW(BANK_SPRAJTY);
	sprajty_klatka();
	BANK_USTAW(p);
}

#ifdef JEST_TLO
__noinline void b_tlo_init(char scena)
{
	unsigned char p = bank_biezacy;
	BANK_USTAW(BANK_SCENY);
	tlo_init(scena);
	BANK_USTAW(p);
}

__noinline void b_tlo_klatka(void)
{
	unsigned char p = bank_biezacy;
	BANK_USTAW(BANK_TLO);
	tlo_klatka();
	BANK_USTAW(p);
}

__noinline void b_tlo_policz(unsigned char zn, unsigned char k, unsigned char atr)
{
	unsigned char p = bank_biezacy;
	BANK_USTAW(BANK_LICZ);
	tlo_policz(zn, k, atr);
	BANK_USTAW(p);
}

__noinline void b_tlo_wszystko(void)
{
	unsigned char p = bank_biezacy;
	BANK_USTAW(BANK_TLO);
	tlo_wszystko();
	BANK_USTAW(p);
}
#endif

#pragma optimize(pop)
