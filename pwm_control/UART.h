/*
 * UART.h
 *
 * Created: 09/12/2026 21:19:46
 *  Author: João Pedro Rocha
 * Modulo de comunicacao serial USART0 (9600 bps, 8N1)
 * Base: aula6_uart (TX) e aula7_uart_rx (RX por interrupcao)
 * Revisado por IA
 */ 



#ifndef UART_H_
#define UART_H_

#include <stdint.h>

#define UART_RX_BUFFER_SIZE 24

void UART_config(void);
void UART_sendByte(uint8_t pByte);
void UART_sendString(const char *pString);
void UART_sendNumber(uint16_t pValue);
uint8_t UART_hasLine(void);
void UART_getLine(char *pDest);

#endif /* UART_H_ */