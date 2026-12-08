/*
 * pwm.c
 *
 * Created: 02/12/2026 16:48:55
 *  Author: João Pedro Rocha
 * Controle de velocidade do motor via PWM usando o Timer0 (fast pwm)
 * Pino de saida: PD6
 * (Prescaler * 256x) (100)
 * Frequencia: F_CPU = 16.000.000 / (64 * 256) ~= 976,5 Hz
 */ 
#include <xc.h>
#include "pwm.h"

static uint8_t gCurrentDutyPercent = 0; //variavel global que vai guardar a % do pwm
void PWM_config(void) {
	DDRD |= (1<<DDD6); //Saida sempre ligada
	PORTD &= ~(1<<PORTD6); //inverter o valor da entrada, garantindo que o motor sempre inicie desligado
	
	TCCR0A = (0<<COM0A1) | (0<<COM0A0) //COM0A1 = 0 -> saida PD6 desconectada inicialmente (0%) - COM0B1 = 0 canal B (PD5) nao utilizado
			|(0<<COM0B1) | (0<<COM0B0)
			| (1<<WGM01) |(1<<WGM00);  //WGM01:=1 junto com WGM02=0, seleciona Modo 3 da tabela (Fast PWM, que conta 0..255)
			
	TCCR0B = (0<<WGM02)| (0<<CS02)|(1<<CS01)|(1<<CS00);
		
	   OCR0A = 0; // começa com o pwm zerado
	   gCurrentDutyPercent = 0;
}

void PWM_setDuty(uint8_t pDutyPercent) { //parametros do pwm
	
	if (pDutyPercent > 100) {
		pDutyPercent = 100; // impede valores maiores que 100% (trava)
	}
	
	gCurrentDutyPercent = pDutyPercent; // Salva o duty para o PWM_getDuty()
	
	if (pDutyPercent == 0) {
		// o OCR0A=0 ainda gera um pulso minimo de 1 tick (~0,4%). necessario forçar o 0v, desconectando o pino (inverter as portas = 0)
		//no caso, a PD6
		TCCR0A &= ~((1<<COM0A1)|(1<<COM0A0));
		PORTD  &= ~(1<<PORTD6);
		OCR0A = 0;
		} else {
		// conecta o sinal PWM no pino PD6 em modo nao-inversor (COM0A1=1, COM0A0=0):
		// fica em 5V enquanto TCNT0 <= OCR0A e cai para 0V no restante do ciclo
		TCCR0A = (TCCR0A & ~(1<<COM0A0)) | (1<<COM0A1);
		// Regra de tres (1..100% -> 0..255).
		// Usamos cast (uint16_t) porque 100 * 255 = 25500 (estouraria um uint8_t de 255)
		OCR0A = (uint8_t)(((uint16_t)pDutyPercent * 255) / 100);
	}
}
uint8_t PWM_getDuty(void) {
	// Retorna o ultimo valor de duty cycle (0..100%) aplicado ao motor
	return gCurrentDutyPercent;
}