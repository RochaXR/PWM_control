/*
 * main.c
 *
 * Created: 12/2/2026 2:07:58 PM
 *  Author: João Pedro Rocha
 */ 
#define F_CPU 16000000
#include <xc.h>
#include <stdint.h>
#include <string.h>         // Para usar strcmp() na comparacao de comandos
#include "avr/interrupt.h"

#include "pwm.h"
#include "Sensor_optico.h"
#include "uart.h"

uint16_t gMotorRpm = 0;
char     gCmdLine[UART_RX_BUFFER_SIZE];

int main(void) {
	DDRB |= (1<<DDB5);    // LED onboard D13 (PB5) como saida (heartbeat de 1s)

	PWM_config();         // Timer0 Fast PWM em PD6 (D6)
	sensor_config();      // INT0 (PD2) + Timer1 CTC (1,000s)
	UART_config();        // Serial 9600 bps, 8N1, RX por interrupcao

	sei();                // Liga interrupcoes globais!

	PWM_setDuty(50);      // Teste inicial: 50%
	UART_sendString("Sistema iniciado! Comandos: READ DUTY | READ SPEED\r\n");

	while (1) {
		// 1. A cada 1,000 segundo exato: atualiza RPM, pisca D13 e envia na Serial
		if (sensor_novaContagem()) {
			gMotorRpm = sensor_gRpm();
			PORTB ^= (1<<PORTB5);

			UART_sendString("PWM: ");
			UART_sendNumber(PWM_getDuty());
			UART_sendString("% | RPM: ");
			UART_sendNumber(gMotorRpm);
			UART_sendString("\r\n");
		}

		// 2. Se chegou um comando completo pelo Monitor Serial: interpreta!
		if (UART_hasLine()) {
			UART_getLine(gCmdLine);

			if (strcmp(gCmdLine, "READ DUTY") == 0) {
				UART_sendString("DUTY: ");
				UART_sendNumber(PWM_getDuty());
				UART_sendString("%\r\n");
				} else if (strcmp(gCmdLine, "READ SPEED") == 0) {
				UART_sendString("SPEED: ");
				UART_sendNumber(gMotorRpm);
				UART_sendString(" RPM\r\n");
				} else {
				UART_sendString("ERRO: comando invalido\r\n");
			}
		}
	}
}