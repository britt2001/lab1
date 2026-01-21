/*
 * display.c
 *
 * Created: 1/19/2026 11:01:40 AM
 *  Author: Britany Barillas
 */ 
#include "Display.h"

void display_init(void)
{
	DDRD |= 0x7F;   // PD0–PD6 como salida
}

void display_num(uint8_t numero)
{
	const uint8_t hexaDisplay[10] =
	{
		0b0111111, // 0
		0b0000110, // 1
		0b1011011, // 2
		0b1001111, // 3
		0b1100110, // 4
		0b1101101, // 5
		0b1111101, // 6
		0b0000111, // 7
		0b1111111, // 8
		0b1101111  // 9
	};

	PORTD = (PORTD & 0x80) | hexaDisplay[numero];
}

