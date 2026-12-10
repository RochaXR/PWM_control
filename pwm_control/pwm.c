/*
 * pwm.c
 *
 * Created: 02/12/2026 16:48:55
 *  Author: João Pedro Rocha
 * Controle de velocidade do motor via PWM usando o Timer0 (fast pwm)
 * Pino de saida: PD6
 * (Prescaler * 256x) (100)
 * Frequencia: F_CPU = 16.000.000 / (64 * 256) ~= 976,5 Hz
 * Fast PWM no Timer0 (~976,5 Hz) em 2 canais para a Ponte H da Datapool:
 *   - Sentido 0: OC0A (PD6 / D6 -> EXT5-5) ativo, PD5 em 0V
 *   - Sentido 1: OC0B (PD5 / D5 -> EXT5-6) ativo, PD6 em 0V
 */

#include <xc.h>
#include "pwm.h"
#include "ponte_h.h"

static uint8_t gCurrentDutyPercent = 0;

void PWM_config(void) {
	// Configura PD6 (OC0A / D6) e PD5 (OC0B / D5) como SAIDAS iniciando em 0V
	DDRD  |=  ((1<<DDD6)|(1<<DDD5));
	PORTD &= ~((1<<PORTD6)|(1<<PORTD5));

	// Timer0 em Fast PWM (WGM02:0 = 011), ambos os canais desconectados (0%)
	TCCR0A = (0<<COM0A1)|(0<<COM0A0)
	       | (0<<COM0B1)|(0<<COM0B0)
	       | (1<<WGM01) |(1<<WGM00);

	// Prescaler 64x (CS02:0 = 011 -> ~976,5 Hz)
	TCCR0B = (0<<WGM02)
	       | (0<<CS02)|(1<<CS01)|(1<<CS00);

	OCR0A = 0;
	OCR0B = 0;
	gCurrentDutyPercent = 0;
}

void PWM_setDuty(uint8_t pDutyPercent) {
	if (pDutyPercent > 100) {
		pDutyPercent = 100;
	}

	gCurrentDutyPercent = pDutyPercent;

	// Primeiro desconecta os 2 canais e garante 0V em ambos (evita curto na Ponte H!)
	TCCR0A &= ~((1<<COM0A1)|(1<<COM0A0)|(1<<COM0B1)|(1<<COM0B0));
	PORTD  &= ~((1<<PORTD6)|(1<<PORTD5));

	if (pDutyPercent == 0) {
		OCR0A = 0;
		OCR0B = 0;
		return;
	}

	uint8_t tOcr = (uint8_t)(((uint16_t)pDutyPercent * 255) / 100);

	if (PONTEH_getDir() == 0) {
		// Sentido 0: liga PWM no canal A (PD6 / D6) e mantem PD5 em 0V
		OCR0A = tOcr;
		TCCR0A |= (1<<COM0A1);
	} else {
		// Sentido 1: liga PWM no canal B (PD5 / D5) e mantem PD6 em 0V
		OCR0B = tOcr;
		TCCR0A |= (1<<COM0B1);
	}
}

uint8_t PWM_getDuty(void) {
	return gCurrentDutyPercent;
}