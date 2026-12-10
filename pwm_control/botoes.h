/*
 * botoes.h
 *
 * Created: 10/12/2026 01:49:49
 *  Author: João Pedro Rocha
 *
 * Teclas da fileira inferior da Datapool (EXT3-4 no GND):
 *   A0 (PC0 <- EXT5-1) -> Tecla 0 = E-STOP (Emergencia)
 *   A1 (PC1 <- EXT5-2) -> Tecla 1 = -PWM (-10%)
 *   A2 (PC2 <- EXT5-3) -> Tecla 2 = +PWM (+10%)
 */

#ifndef BOTOES_H_
#define BOTOES_H_

#include <stdint.h>

#define BTN_NENHUM  0
#define BTN_ESTOP   1
#define BTN_MENOS   2
#define BTN_MAIS    3
#define BTN_ACC     4

void BOTOES_config(void);
uint8_t BOTOES_lerEvento(void);

#endif /* BOTOES_H_ */