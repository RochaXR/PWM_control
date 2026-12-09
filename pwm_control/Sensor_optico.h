/*
 * Sensor_optico.h
 *
 * Created: 09/12/2026 19:56:30
 *  Author: João Pedro Rocha
 */ 


#ifndef SENSOR_OPTICO_H_
#define SENSOR_OPTICO_H_
#include <stdint.h>
// Configura entrada PD2 (INT0 borda de descida) e Timer1 CTC (1,000s)
void sensor_config(void);
// Retorna a ultima velocidade medida em RPM (leitura atomica segura de 16 bits)
uint16_t sensor_gRpm(void);
// Retorna 1 quando completa uma nova janela de 1 segundo (e ja limpa a flag)
uint8_t sensor_novaContagem(void);




#endif /* SENSOR_OPTICO_H_ */