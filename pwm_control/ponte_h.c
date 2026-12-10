/*
 * ponte_h.c
 *
 * Created: 09/12/2026 22:21:43
 *  Author: João Pedro Rocha
 * Controle logico de sentido para a Ponte H de 2 pinos da Datapool (EXT5-5 e EXT5-6):
 *   DIR = 0 -> PWM sai em PD6 (OC0A / D6) e PD5 fica em 0V
 *   DIR = 1 -> PWM sai em PD5 (OC0B / D5) e PD6 fica em 0V
 */

#include <xc.h>
#include "ponte_h.h"

static uint8_t gSentidoAtual = 0;

void PONTEH_config(void) {
	gSentidoAtual = 0;
}

void PONTEH_setDir(uint8_t pDir) {
	if (pDir == 0) {
		gSentidoAtual = 0;
	} else {
		gSentidoAtual = 1;
	}
}

uint8_t PONTEH_getDir(void) {
	return gSentidoAtual;
}