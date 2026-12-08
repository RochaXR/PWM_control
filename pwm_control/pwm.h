/*
 * pwm.h
 *
 * Created: 02/12/2026 16:48:38
 *  Author: João Pedro Rocha
 */ 


#ifndef PWM_H_
#define PWM_H_
#include <stdint.h>

void PWM_config(void);
void PWM_setDuty(uint8_t PWM_getPercent);
uint8_t PWM_getDuty(void);



#endif /* PWM_H_ */