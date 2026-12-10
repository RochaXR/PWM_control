/*
 * UART.c
 *
 * Created: 09/12/2026 21:18:46
 *  Author: João Pedro Rocha
 * USART0 @ 16 MHz -> 9600 bps (UBRR0 = 103, erro 0,16%)
 * Frame: 8N1 (8 bits de dados, sem paridade, 1 stop bit - padrao Serial Monitor)
 * Revisado por IA
 */
 

 

#include <xc.h>
#include "avr/interrupt.h"
#include "uart.h"

static volatile char    gRxBuffer[UART_RX_BUFFER_SIZE]; // Guarda texto chegando da serial
static volatile uint8_t gRxIndex = 0;                   // Posicao atual no buffer
static volatile uint8_t gLineReady = 0;                 // Flag: 1 = usuario apertou Enter

void UART_config(void) {
	// 1. Velocidade normal (sem double speed)
	UCSR0A = (0<<U2X0);

	// 2. Habilita receptor (RXEN0), transmissor (TXEN0) e interrupcao de RX (RXCIE0)
	UCSR0B = (1<<RXEN0)|(1<<TXEN0)|(1<<RXCIE0)|(0<<UCSZ02);

	// 3. Modo assincrono (00), sem paridade (00), 1 stop bit (0), 8 bits de dados (11) -> 8N1
	UCSR0C = (0<<UMSEL01)|(0<<UMSEL00)
	       | (0<<UPM01)  |(0<<UPM00)
	       | (0<<USBS0)
	       | (1<<UCSZ01) |(1<<UCSZ00);

	// 4. Baud rate 9600 bps @ 16 MHz: (16.000.000 / (16 * 9600)) - 1 = 103
	UBRR0 = 103;
}

void UART_sendByte(uint8_t pByte) {
	// Semaforo: aguarda o registrador de transmissao esvaziar (UDRE0 == 1)
	while ((UCSR0A & (1<<UDRE0)) == 0);
	UDR0 = pByte; // Escreve o byte para o hardware enviar no pino TX (PD1)
}

void UART_sendString(const char *pString) {
	// Percorre a string ate o terminador nulo '\0' (valor 0)
	while (*pString != 0) {
		UART_sendByte((uint8_t)(*pString));
		pString++;
	}
}

void UART_sendNumber(uint16_t pValue) {
	char tDigits[6]; // uint16_t vai ate 65535 (maximo 5 digitos)
	uint8_t tCount = 0;

	if (pValue == 0) {
		UART_sendByte('0');
		return;
	}

	// Extrai os digitos de tras para frente usando resto por 10
	while (pValue > 0) {
		tDigits[tCount] = (char)('0' + (pValue % 10));
		pValue = pValue / 10;
		tCount++;
	}

	// Envia na ordem certa (do digito mais significativo para o menor)
	while (tCount > 0) {
		tCount--;
		UART_sendByte((uint8_t)tDigits[tCount]);
	}
}

// Interrupcao de recepcao: dispara cada vez que chega 1 letra no pino RX (PD0)
ISR(USART_RX_vect) {
	uint8_t tByte = UDR0; // Sempre le UDR0 para limpar a flag RXC0

	// Se ja tem uma linha pronta esperando leitura no main, descarta novos bytes
	if (gLineReady != 0) {
		return;
	}

	// Fim de linha (Enter = '\n' ou '\r')
	if (tByte == '\n' || tByte == '\r') {
		if (gRxIndex > 0) {
			gRxBuffer[gRxIndex] = '\0'; // Fecha a string C com terminador nulo
			gLineReady = 1;             // Avisa o main.c que o comando esta completo
		}
	} else {
		// Guarda o caractere no buffer (protege contra estouro de tamanho)
		if (gRxIndex < (UART_RX_BUFFER_SIZE - 1)) {
			gRxBuffer[gRxIndex] = (char)tByte;
			gRxIndex++;
		}
	}
}

uint8_t UART_hasLine(void) {
	return gLineReady;
}

void UART_getLine(char *pDest) {
	uint8_t tIdx = 0;

	// Copia o comando recebido para o main.c e libera o buffer para o proximo
	while (gRxBuffer[tIdx] != '\0') {
		pDest[tIdx] = gRxBuffer[tIdx];
		tIdx++;
	}
	pDest[tIdx] = '\0';

	gRxIndex = 0;
	gLineReady = 0;
}