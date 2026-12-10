/*
 * main.c
 *
 * Created: 12/2/2026 2:07:58 PM
 *  Author: João Pedro Rocha
 * Revisado por IA
 */ 
#define F_CPU 16000000
#include <xc.h>
#include <stdint.h>
#include <string.h>         // strcmp() e strncmp()
#include "avr/interrupt.h"

#include "pwm.h"
#include "Sensor_optico.h"
#include "uart.h"
#include "ponte_h.h"


uint16_t gMotorRpm  = 0;
uint8_t  gDutyAtual = 0;    // Duty cycle aplicado agora no PWM (comeca parado = 0%)
uint8_t  gDutyAlvo  = 0;    // Duty cycle desejado pelo usuario (comando DUTY)
uint8_t  gAccTaxa   = 10;   // Rampa padrao: 10%/s (alteravel pelo comando ACC)
uint8_t gDirAlvo = 0; // Sentido desejado (so inverte na Ponte H quando PWM chegar em 0%)

char gCmdLine[UART_RX_BUFFER_SIZE];

// Converte texto (ex: "50" ou "-10") para numero inteiro.
// Retorna 1 se for valido, ou 0 se tiver letras / estiver vazio.
uint8_t parseNumero(const char *pTexto, int16_t *pResultado) {
	int16_t tSinal = 1;
	int16_t tValor = 0;

	if (*pTexto == '\0') {
		return 0; // Parametro vazio -> invalido
	}

	// Verifica se o usuario digitou numero negativo (ex: DUTY -10)
	if (*pTexto == '-') {
		tSinal = -1;
		pTexto++;
		if (*pTexto == '\0') {
			return 0; // Digitou so "-" sem numero
		}
	}

	// Le cada digito e garante que sao apenas numeros '0'..'9'
	while (*pTexto != '\0') {
		if (*pTexto < '0' || *pTexto > '9') {
			return 0; // Encontrou letra ou simbolo invalido!
		}
		if (tValor < 1000) { // Trava simples para evitar overflow de int16_t
			tValor = (tValor * 10) + (*pTexto - '0');
		}
		pTexto++;
	}

	*pResultado = tValor * tSinal;
	return 1;
}


// Avanca gDutyAtual suavemente em direcao a gDutyAlvo (com rampa de descida na inversao!)
void RAMPA_atualizar(void) {
	// Se o sentido pedido for diferente do atual: desacelera suavemente ate 0% primeiro!
	if (gDirAlvo != PONTEH_getDir()) {
		if (gDutyAtual > gAccTaxa) {
			gDutyAtual -= gAccTaxa; // Rampa de descida
			PWM_setDuty(gDutyAtual);
			} else {
			gDutyAtual = 0;
			PWM_setDuty(0);          // Parou o motor em 0%
			PONTEH_setDir(gDirAlvo); // Agora inverte a Ponte H com seguranca!
		}
		return;
	}

	// Mesmo sentido: rampa normal de subida ou descida ate gDutyAlvo
	if (gDutyAtual < gDutyAlvo) {
		if ((gDutyAlvo - gDutyAtual) > gAccTaxa) {
			gDutyAtual += gAccTaxa;
			} else {
			gDutyAtual = gDutyAlvo;
		}
		PWM_setDuty(gDutyAtual);
		} else if (gDutyAtual > gDutyAlvo) {
		if ((gDutyAtual - gDutyAlvo) > gAccTaxa) {
			gDutyAtual -= gAccTaxa;
			} else {
			gDutyAtual = gDutyAlvo;
		}
		PWM_setDuty(gDutyAtual);
	}
}

int main(void) {
	DDRB |= (1<<DDB5);    // LED onboard D13 (PB5) como saida (heartbeat de 1s)

	PWM_config();         // Timer0 Fast PWM em PD6 (D6)
	PONTEH_config();      // Configura pinos IN1 (PD4) e IN2 (PD5) da Ponte H
	sensor_config();      // INT0 (PD2) + Timer1 CTC (1,000s)
	UART_config();        // Serial 9600 bps, 8N1, RX por interrupcao

	sei();                // Liga interrupcoes globais!

	PWM_setDuty(0);       // Motor inicia parado (0%) por seguranca
	UART_sendString("Sistema OK! Cmds: DUTY 0..100 | ACC 1..100 | READ DUTY | READ SPEED\r\n");

	while (1) {
		// 1. A cada 1,000 segundo exato: atualiza rampa, le RPM, pisca D13 e imprime
		if (sensor_novaContagem()) {
			RAMPA_atualizar();
			gMotorRpm = sensor_gRpm();
			PORTB ^= (1<<PORTB5);

			UART_sendString("PWM: ");
			UART_sendNumber(PWM_getDuty());
			UART_sendString("% (Alvo: ");
			UART_sendNumber(gDutyAlvo);
			UART_sendString("%) | RPM: ");
			UART_sendNumber(gMotorRpm);
			UART_sendString(" | DIR: ");
			UART_sendNumber(PONTEH_getDir());
			UART_sendString("\r\n");
		}

		// 2. Interpreta comandos recebidos pela Serial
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

				} else if (strncmp(gCmdLine, "DUTY ", 5) == 0) {
				int16_t tValor = 0;
				if (!parseNumero(gCmdLine + 5, &tValor)) {
					UART_sendString("ERRO: parametro invalido\r\n");
					} else if (tValor < 0 || tValor > 100) {
					UART_sendString("ERRO: DUTY fora da faixa (0..100)\r\n");
					} else {
					gDutyAlvo = (uint8_t)tValor;
					UART_sendString("OK: DUTY alvo = ");
					UART_sendNumber(gDutyAlvo);
					UART_sendString("%\r\n");
				}

				} else if (strncmp(gCmdLine, "ACC ", 4) == 0) {
				int16_t tValor = 0;
				if (!parseNumero(gCmdLine + 4, &tValor)) {
					UART_sendString("ERRO: parametro invalido\r\n");
					} else if (tValor < 1 || tValor > 100) {
					UART_sendString("ERRO: ACC fora da faixa (1..100)\r\n");
					} else {
					gAccTaxa = (uint8_t)tValor;
					UART_sendString("OK: ACC = ");
					UART_sendNumber(gAccTaxa);
					UART_sendString("%/s\r\n");
				}

							} else if (strncmp(gCmdLine, "DIR ", 4) == 0) {
							int16_t tValor = 0;
							if (!parseNumero(gCmdLine + 4, &tValor)) {
								UART_sendString("ERRO: parametro invalido\r\n");
								} else if (tValor != 0 && tValor != 1) {
								UART_sendString("ERRO: DIR deve ser 0 ou 1\r\n");
								} else {
								gDirAlvo = (uint8_t)tValor;
								UART_sendString("OK: DIR alvo = ");
								UART_sendNumber(gDirAlvo);
								UART_sendString("\r\n");
							}
					
				

				} else {
				UART_sendString("ERRO: comando invalido\r\n");
			}
		}
	}
}		
					