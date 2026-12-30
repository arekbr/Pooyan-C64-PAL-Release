// The port reads the controls and queues SID commands. Coin meters and cabinet rotation are
// inactive.
#include "sprzet.h"
#include "dzwiek.h"

u8 sprzet_wejscie(u8 nr)
{
	return wejscie_port(nr);
}

void sprzet_dzwiek(u8 polecenie)	// Send the command to the frame interrupt.
{
	dzwiek_polecenie(polecenie);
}

void sprzet_zatrzask(u8 n, u8 bit)
{
}
