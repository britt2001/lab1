/*
 * juegodecarreras.c
 *
 * Created: 1/19/2026 11:01:00 AM
 * Author : Britany Barillas
 */ 

#define F_CPU 16000000UL
#define  META 9
#include <avr/io.h>
#include <avr/interrupt.h>
#include "display/Display.h"
#include <util/delay.h>

/* ===== ESTADOS ===== */
typedef enum {
	IDLE,
	COUNTDOWN,
	RUNNING,
	FINISHED
} system_state_t;

/* ===== Variables globales ===== */
volatile system_state_t state = IDLE;
volatile uint8_t counter_A = 0;
volatile uint8_t counter_B = 0;
volatile uint8_t last_pinc;


/* ===== Prototipos ===== */
void gpio_init(void);
void mostrar_ganador(uint8_t jugador);
void cuenta_regresiva(void);
/* ===== MAIN ===== */
int main(void)
{
	gpio_init();
	display_init();
	display_num(0);
	sei();

	while (1)
	{
		if (state == COUNTDOWN)
		{
			// Reset contadores y LEDs
			counter_A = 0;
			counter_B = 0;

			PORTB &= 0x30;
			PORTC &= ~((1 << PC3) | (1 << PC4));

			// Cuenta regresiva 5 ? 0
			for (int8_t i = 5; i >= 0; i--)
			{
				display_num(i);
				_delay_ms(1000);
			}

			state = RUNNING;  // AHORA sí empieza el juego
		}
	}
}

/* ===== GPIO INIT ===== */
void gpio_init(void)
{
	// LEDs como salida
	DDRB = 0x3F;
	DDRC |= (1 << DDC3)| (1 << DDC4);

	// Botones A1 y A2 como entrada con pull-up
	DDRC &= ~((1 << DDC1) | (1 << DDC2)|(1 << DDC0));
	PORTC |= (1 << PORTC1) | (1 << PORTC2) |(1 << DDC0);

	// Habilitar PCINT para PORTC
	PCICR |= (1 << PCIE1);              // Grupo PCINT[14:8]
	PCMSK1 |= (1 << PCINT9) | (1 << PCINT10)|(1 << PCINT8); // A1 y A2

	last_pinc = PINC;
}
void cuenta_regresiva(void)
{
	for (int8_t i = 5; i >= 0; i--)
	{
		display_num(i);
		_delay_ms(1000);
	}
}
/* ===== ISR BOTÓN A (INT0) ===== */
ISR(PCINT1_vect)
{
	uint8_t current_pinc = PINC;
	uint8_t changed = current_pinc ^ last_pinc;

	// Botón de inicio
	if (changed & (1 << PC0))
	{
		_delay_ms(25);
		if (!(PINC & (1 << PC0))&& state == IDLE) // flanco de bajada
		{
			//switch (state)
				/*// Iniciar / reiniciar juego
				state = IDLE;
				counter_A = 0;
				counter_B = 0;

				PORTB &= 0x30;  // Limpia LEDs jugador 1
				PORTC &= ~((1 << PC3) | (1 << PC4));
				
				cuenta_regresiva();*/
				state = COUNTDOWN;
			}
		}

		/* ===== JUGADOR 1 (A1 / PC1) ===== */
		if (changed & (1 << PC1))
		{
			_delay_ms(25);

			if (!(PINC & (1 << PC1)) && state == RUNNING)
			{
				counter_A++;

				// Mostrar contador A en D8–D11
				PORTB = (PORTB & 0x30) | (counter_A & 0x0F);

				if (counter_A >= META)
				{
					state = FINISHED;
					mostrar_ganador(1);
				}
			}
		}

		/* ===== JUGADOR 2 (A2 / PC2) ===== */
		if (changed & (1 << PC2))
		{
			_delay_ms(25);

			if (!(PINC & (1 << PC2)) && state == RUNNING)
			{
				counter_B++;

				// Mostrar contador B
				PORTB = (PORTB & 0x0F) | ((counter_B & 0x03) << 4);
				PORTC = (PORTC & ~((1 << PC3) | (1 << PC4)))
				| (((counter_B >> 2) & 0x03) << 3);

				if (counter_B >= META)
				{
					state = FINISHED;
					mostrar_ganador(2);
				}
			}
		}

		last_pinc = current_pinc;
	}
/*void mostrar_ganador(uint8_t jugador)
{
	if (jugador == 1)
	{
		// Jugador 1 gana ? D8–D11 ON, los otros OFF
		PORTB = (PORTB & 0x30) | 0x0F;   // PB0–PB3 encendidos
		PORTB &= ~(0x30);               // PB4–PB5 apagados
		PORTC &= ~((1 << PC3) | (1 << PC4)); // A3–A4 apagados
	}
	else if (jugador == 2)
	{
		// Jugador 2 gana ? D12–D13 y A3–A4 ON, los otros OFF
		PORTB = (PORTB & 0x0F) | 0x30;   // PB4–PB5 encendidos
		PORTB &= ~(0x0F);               // PB0–PB3 apagados
		PORTC |= (1 << PC3) | (1 << PC4); // A3–A4 encendidos
	}
}*/
void mostrar_ganador(uint8_t jugador)
{
	if (jugador == 1)
	{
		// LEDs jugador 1 ON, jugador 2 OFF
		PORTB = (PORTB & 0x30) | 0x0F;   // PB0–PB3 ON
		PORTB &= ~(0x30);               // PB4–PB5 OFF
		PORTC &= ~((1 << PC3) | (1 << PC4));

		display_num(1);   // ?? Mostrar 1 en el display
	}
	else if (jugador == 2)
	{
		// LEDs jugador 2 ON, jugador 1 OFF
		PORTB = (PORTB & 0x0F) | 0x30;   // PB4–PB5 ON
		PORTB &= ~(0x0F);               // PB0–PB3 OFF
		PORTC |= (1 << PC3) | (1 << PC4);

		display_num(2);   // ?? Mostrar 2 en el display
	}
}


/* ===== ISR BOTÓN B (INT1) ===== */
/*ISR(INT1_vect)
{
	if (state == RUNNING)
	{
		counter_B++;

		// PB4–PB5 (D12–D13) ? bits 0–1
		PORTB = (PORTB & 0x0F) | ((counter_B & 0x03) << 4);

		// PC3–PC4 (A3–A4) ? bits 2–3
		PORTC = (PORTC & ~((1<<PC3)|(1<<PC4)))
		| (((counter_B >> 2) & 0x03) << 3);
	}
}*/


