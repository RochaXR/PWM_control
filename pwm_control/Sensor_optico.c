/*
 * Sensor_optico.c
 *
 * Created: 09/12/2026 19:56:04
 *  Author: João Pedro Rocha
 * Revisado por IA
 */ 
#include <xc.h>
#include "avr/interrupt.h"  // Necessario para ISR(), sei() e cli()
#include "Sensor_optico.h"


static volatile uint16_t gContaPulso = 0;  // conta pulsos do sensor dentro de 1s
static volatile uint16_t gRpmAtual = 0;  // guarda o ultimo RPM calculado
static volatile uint8_t  gNovoRpm = 0;  // flag: 1 = nova leitura pronta
// dispara toda vez que o furo do disco passa pelo sensor
ISR(INT0_vect) {
	gContaPulso++;
}
// dispara a cada 1,000 segundo exato (TCNT1 == OCR1A)
ISR(TIMER1_COMPA_vect) {
	gRpmAtual = gContaPulso * 60; // 1 pulso => pulsos em 1 segundo * 60 = voltas por minuto (RPM)
	gContaPulso = 0;     // Zera contador para a proxima janela de 1s
	gNovoRpm = 1;     // Avisa o main.c que ja tem leitura nova
}
void sensor_config(void) {
	// 1. Configura pino PD2 (INT0 / D2) como ENTRADA (0) com pull-up interno (1 = 5V em repouso)
	DDRD  &= ~(1<<DDD2);
	PORTD |=  (1<<PORTD2);
	// 2. Configura interrupcao externa INT0 na borda de descida (ISC01=1, ISC00=0)
	EICRA  = (EICRA & ~(1<<ISC00)) | (1<<ISC01);
	EIFR   = (1<<INTF0);  // Limpa eventual flag fantasma no boot (no AVR limpa escrevendo 1!)
	EIMSK |= (1<<INT0);   // Liga a interrupcao externa INT0
	// 3. Configura Timer1 no Modo 4 (CTC com topo em OCR1A: WGM13:0 = 0100)
	TCCR1A = (0<<WGM11)|(0<<WGM10);
	TCCR1B = (0<<WGM13)|(1<<WGM12)          // Modo 4: CTC (zera sozinho ao bater em OCR1A)
	| (1<<CS12)|(0<<CS11)|(0<<CS10); // Marcha 4: Prescaler 256x (62.500 Hz)
	TCNT1  = 0;           // Zera contador para a 1a janela ter exatos 1,000s
	OCR1A  = 62499;       // 0 ate 62499 = 62.500 ticks = 1,000 segundo cravado
	TIMSK1 = (1<<OCIE1A); // Habilita interrupcao de comparacao A (TIMER1_COMPA_vect)
}
uint16_t sensor_gRpm(void) {
	uint16_t tRpm;
	// Leitura atomica de 16 bits (AVR e 8 bits -> copia 2 bytes sem risco de ISR no meio!)
	cli();
	tRpm = gRpmAtual;
	sei();
	return tRpm;
}
uint8_t sensor_novaContagem(void) {
	if (gNovoRpm!= 0) {
		gNovoRpm = 0;  
		return 1;
	}
	return 0;
}