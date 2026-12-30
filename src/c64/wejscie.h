// Joystick port 2 and keyboard input.
// The game reads latched port bytes through sprzet_wejscie. A pressed switch clears its bit.
// IN0 carries Start on bit 3. IN1 carries Up, Down and Fire on bits 2, 3 and 4. IN2 stays at $ff.
// DSW0 and DSW1 select free play and three lives.
// Sample the controls once before each game step.
// The keyboard shares the CIA lines with both joysticks. F1 starts, W and S move the basket,
// Space fires.
#ifndef WEJSCIE_H
#define WEJSCIE_H

void wejscie_init(void);		// Set CIA1 port directions.
void wejscie_klatka(void);		// Read and latch IN0 and IN1.
unsigned char wejscie_port(unsigned char nr);	// Return the selected port.

#pragma compile("wejscie.c")
#endif
