/*
 * main.c
 *
 * Created: 12/2/2026 2:07:58 PM
 *  Author: João Pedro Rocha
 */ 
#define F_CPU 16000000
#include <xc.h>


int main(void){
	PWM_config();
	PWM_setDuty(50); //PWM em 50%, OCR0A = 127
    while(1)
    {
        //TODO:: Please write your application code 
    }
}