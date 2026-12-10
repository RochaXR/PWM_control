/*
 * main.c - Projeto Final CA6 Microcontroladores (ATmega328P / Bancada Datapool PIC-2377)
 * Controle em Laco Aberto: PWM 2 canais (D6/D5), Sensor RPM (D2), UART 9600,
 * Rampa ACC, Ponte H, Teclas 0/1/2 (A0/A1/A2) e Buzzer (D7).
 */

#define F_CPU 16000000
#include <xc.h>
#include <stdint.h>
#include <string.h>
#include "avr/interrupt.h"
#include "util/delay.h"

#include "pwm.h"
#include "Sensor_optico.h"
#include "uart.h"
#include "ponte_h.h"
#include "botoes.h"

uint16_t gMotorRpm   = 0;
uint8_t  gDutyAtual  = 0;
uint8_t  gDutyAlvo   = 0;
uint8_t  gAccTaxa    = 10;  // Rampa padrao: 10%/s
uint8_t  gDirAlvo    = 0;   // Sentido desejado (0 ou 1)
uint8_t  gEstopAtivo = 0;   // 1 = emergencia travada em 0%

char gCmdLine[UART_RX_BUFFER_SIZE];

// Aciona o Buzzer da Datapool (PD7 / D7 -> EXT1 pino 1): 0 = bip curto, 1 = bip longo
void BUZZER_bip(uint8_t pLongo) {
	PORTD |= (1<<PORTD7);
	if (pLongo) {
		_delay_ms(250);
	} else {
		_delay_ms(40);
	}
	PORTD &= ~(1<<PORTD7);
}

uint8_t parseNumero(const char *pTexto, int16_t *pResultado) {
	int16_t tSinal = 1;
	int16_t tValor = 0;

	if (*pTexto == '\0') { return 0; }
	if (*pTexto == '-') {
		tSinal = -1;
		pTexto++;
		if (*pTexto == '\0') { return 0; }
	}
	while (*pTexto != '\0') {
		if (*pTexto < '0' || *pTexto > '9') { return 0; }
		if (tValor < 1000) { tValor = (tValor * 10) + (*pTexto - '0'); }
		pTexto++;
	}
	*pResultado = tValor * tSinal;
	return 1;
}

void RAMPA_atualizar(void) {
	if (gEstopAtivo != 0) {
		return; // Em emergencia, motor fica bloqueado em 0%
	}

	// Se pediu inversao de sentido: desacelera suavemente ate 0% antes de virar!
	if (gDirAlvo != PONTEH_getDir()) {
		if (gDutyAtual > gAccTaxa) {
			gDutyAtual -= gAccTaxa;
			PWM_setDuty(gDutyAtual);
		} else {
			gDutyAtual = 0;
			PWM_setDuty(0);
			PONTEH_setDir(gDirAlvo);
		}
		return;
	}

	// Mesmo sentido: rampa suave ate gDutyAlvo
	if (gDutyAtual < gDutyAlvo) {
		if ((gDutyAlvo - gDutyAtual) > gAccTaxa) { gDutyAtual += gAccTaxa; }
		else { gDutyAtual = gDutyAlvo; }
		PWM_setDuty(gDutyAtual);
	} else if (gDutyAtual > gDutyAlvo) {
		if ((gDutyAtual - gDutyAlvo) > gAccTaxa) { gDutyAtual -= gAccTaxa; }
		else { gDutyAtual = gDutyAlvo; }
		PWM_setDuty(gDutyAtual);
	}
}

int main(void) {
	DDRB  |=  (1<<DDB5);    // LED onboard D13 (PB5) = heartbeat 1s
	DDRD  |=  (1<<DDD7);    // Buzzer Datapool D7 (PD7 -> EXT1-1)
	PORTD &= ~(1<<PORTD7);  // Buzzer inicia desligado

	PONTEH_config();        // Sentido inicial 0
	PWM_config();           // Timer0 Fast PWM nos canais D6 (OC0A) e D5 (OC0B)
	sensor_config();        // INT0 (PD2) + Timer1 CTC (1,000s)
	UART_config();          // Serial 9600 bps, 8N1
	BOTOES_config();        // Teclas 0 (E-STOP), 1 (-PWM), 2 (+PWM) em A0/A1/A2

	sei();                  // Liga interrupcoes globais!

	PWM_setDuty(0);
	UART_sendString("Sistema OK! Cmds: DUTY | ACC | DIR | READ DUTY | READ SPEED | RESET\r\n");

	while (1) {
		// 0. Leitura dos botoes fisicos da Datapool
		uint8_t tBotao = BOTOES_lerEvento();
		if (tBotao == BTN_ESTOP) {
			if (gEstopAtivo == 0) {
				gEstopAtivo = 1;
				gDutyAlvo   = 0;
				gDutyAtual  = 0;
				PWM_setDuty(0);
				BUZZER_bip(1); // Bip longo de alerta!
				UART_sendString("!!! E-STOP ACIONADO - MOTOR PARADO !!!\r\n");
			} else {
				gEstopAtivo = 0;
				BUZZER_bip(0); // Bip curto de confirmacao
				UART_sendString("OK: E-STOP liberado\r\n");
			}
		} else if (tBotao == BTN_MAIS && gEstopAtivo == 0) {
			if (gDutyAlvo <= 90) { gDutyAlvo += 10; } else { gDutyAlvo = 100; }
			BUZZER_bip(0);
			UART_sendString("BTN +PWM -> Alvo: ");
			UART_sendNumber(gDutyAlvo);
			UART_sendString("%\r\n");
		} else if (tBotao == BTN_MENOS && gEstopAtivo == 0) {
			if (gDutyAlvo >= 10) { gDutyAlvo -= 10; } else { gDutyAlvo = 0; }
			BUZZER_bip(0);
			UART_sendString("BTN -PWM -> Alvo: ");
			UART_sendNumber(gDutyAlvo);
			UART_sendString("%\r\n");
		
		} else if (tBotao == BTN_ACC) {
		if      (gAccTaxa < 10) { gAccTaxa = 10; }
		else if (gAccTaxa < 20) { gAccTaxa = 20; }
		else if (gAccTaxa < 50) { gAccTaxa = 50; }
		else                    { gAccTaxa = 5;  }
		BUZZER_bip(0);
		UART_sendString("BTN ACC -> ");
		UART_sendNumber(gAccTaxa);
		UART_sendString("%/s\r\n");
		}

		// 1. A cada 1,000 segundo exato: rampa, RPM, LED D13 e telemetria Serial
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
			if (gEstopAtivo != 0) {
				BUZZER_bip(0); // Alarme pulsante a cada 1s enquanto E-STOP estiver ativo!
				UART_sendString(" [E-STOP]");
			}
			UART_sendString("\r\n");
		}

		// 2. Comandos recebidos pela Serial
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

			} else if (strcmp(gCmdLine, "RESET") == 0) {
				gEstopAtivo = 0;
				BUZZER_bip(0);
				UART_sendString("OK: E-STOP liberado\r\n");

			} else if (strncmp(gCmdLine, "DUTY ", 5) == 0) {
				int16_t tValor = 0;
				if (!parseNumero(gCmdLine + 5, &tValor)) {
					UART_sendString("ERRO: parametro invalido\r\n");
				} else if (tValor < 0 || tValor > 100) {
					UART_sendString("ERRO: DUTY fora da faixa (0..100)\r\n");
				} else if (gEstopAtivo != 0) {
					UART_sendString("ERRO: E-STOP ativo! Envie RESET\r\n");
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