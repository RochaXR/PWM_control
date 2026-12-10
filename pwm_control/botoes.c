/*
 * botoes.c
 *
 * Created: 10/12/2026 01:49:28
 *  Author: João Pedro Rocha
 */
#define F_CPU 16000000
#include <xc.h>
#include "util/delay.h"
#include "botoes.h"

static uint8_t gAntEstop = 1;
static uint8_t gAntMenos = 1;
static uint8_t gAntMais  = 1;
static uint8_t gAntAcc = 1;

void BOTOES_config(void) {
	// PC0 (A0), PC1 (A1), PC2 (A2) e como ENTRADAS com pull-up interno ligado
	DDRC  &= ~((1<<DDC0)|(1<<DDC1)|(1<<DDC2)|(1<<DDC3));
	PORTC |=  ((1<<PORTC0)|(1<<PORTC1)|(1<<PORTC2)|(1<<PORTC3));
}

uint8_t BOTOES_lerEvento(void) {
	uint8_t tAtual;

	// 1. Prioridade maxima: Tecla 0 = E-STOP (PC0 / A0)
	tAtual = (PINC & (1<<PINC0)) ? 1 : 0;
	if (tAtual == 0 && gAntEstop == 1) {
		_delay_ms(20); // Debounce mecanico
		if ((PINC & (1<<PINC0)) == 0) {
			gAntEstop = 0;
			return BTN_ESTOP;
		}
		} else if (tAtual == 1) {
		gAntEstop = 1;
	}

	// 2. Tecla 1 = -PWM (PC1 / A1)
	tAtual = (PINC & (1<<PINC1)) ? 1 : 0;
	if (tAtual == 0 && gAntMenos == 1) {
		_delay_ms(20);
		if ((PINC & (1<<PINC1)) == 0) {
			gAntMenos = 0;
			return BTN_MENOS;
		}
		} else if (tAtual == 1) {
		gAntMenos = 1;
	}

	// 3. Tecla 2 = +PWM (PC2 / A2)
	tAtual = (PINC & (1<<PINC2)) ? 1 : 0;
	if (tAtual == 0 && gAntMais == 1) {
		_delay_ms(20);
		if ((PINC & (1<<PINC2)) == 0) {
			gAntMais = 0;
			return BTN_MAIS;
		}
		} else if (tAtual == 1) {
		gAntMais = 1;
		// 4. Tecla 3 = Ciclar ACC (PC3 / A3)
		tAtual = (PINC & (1<<PINC3)) ? 1 : 0;
		if (tAtual == 0 && gAntAcc == 1) {
			_delay_ms(20);
			if ((PINC & (1<<PINC3)) == 0) {
				gAntAcc = 0;
				return BTN_ACC;
			}
			} else if (tAtual == 1) {
			gAntAcc = 1;
		}
	}

	return BTN_NENHUM;
}