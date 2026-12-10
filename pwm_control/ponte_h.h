/*
 * ponte_h.h
 *
 * Created: 09/12/2026 22:21:12
 *  Author: João Pedro Rocha
 */ 

#ifndef PONTE_H_H_
#define PONTE_H_H_

#include <stdint.h>

void PONTEH_config(void);
void PONTEH_setDir(uint8_t pDir);  // 0 = horario, 1 = anti-horario
uint8_t PONTEH_getDir(void);

#endif /* PONTE_H_H_ */