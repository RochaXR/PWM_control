/*
 * ponte_h.c
 *
 * Created: 09/12/2026 22:21:43
 *  Author: João Pedro Rocha
 * Tabela verdade da Ponte H:
 *   DIR = 0 (Horario):      IN1 (PD4) = 1 (5V), IN2 (PD5) = 0 (0V)
 *   DIR = 1 (Anti-horario): IN1 (PD4) = 0 (0V), IN2 (PD5) = 1 (5V)
 */

#include <xc.h>
#include "ponte_h.h"

static uint8_t gSentidoAtual = 0;

void PONTEH_config(void) {
	// Configura PD4 (IN1 / D4) e PD5 (IN2 / D5) como SAIDAS
	DDRD |= (1<<DDD4)|(1<<DDD5);

	// Inicia no sentido 0 (horario)
	PONTEH_setDir(0);
}

void PONTEH_setDir(uint8_t pDir) {
	if (pDir == 0) {
		// Sentido 0: IN1 = 1, IN2 = 0
		PORTD = (PORTD & ~(1<<PORTD5)) | (1<<PORTD4);
		gSentidoAtual = 0;
	} else {
		// Sentido 1: IN1 = 0, IN2 = 1
		PORTD = (PORTD & ~(1<<PORTD4)) | (1<<PORTD5);
		gSentidoAtual = 1;
	}
}

uint8_t PONTEH_getDir(void) {
	return gSentidoAtual;
}