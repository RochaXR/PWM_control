/*
 * main.c
 *
 * Created: 12/2/2026 2:07:58 PM
 *  Author: João Pedro Rocha
 */ 
#define F_CPU 16000000
#include <xc.h>
#include <stdint.h>
#include "avr/interrupt.h"

#include "pwm.h"
#include "Sensor_optico.h"

uint16_t gMotorRpm = 0;

int main(void) {
	DDRB |= (1<<DDB5);    // LED onboard D13 (PB5) como saida (pisca a cada 1s)

	PWM_config();         // Configura Timer0 Fast PWM em PD6 (D6)
	sensor_config();      // Configura INT0 (PD2) + Timer1 CTC (1,000s)

	sei();                // Liga interrupcoes globais!

	PWM_setDuty(50);      // Teste inicial: PWM em 50% (OCR0A = 127)

	while (1) {
		if (sensor_novaContagem()) {       // Completou 1,000s exato?
			gMotorRpm = sensor_gRpm();     // Atualiza velocidade em RPM
			PORTB ^= (1<<PORTB5);          // Inverte LED D13 (heartbeat de 1s)
		}
	}
}