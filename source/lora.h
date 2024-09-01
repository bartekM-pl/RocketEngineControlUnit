/*
 * lora.h
 *
 *  Created on: 5 paź 2020
 *      Author: bartek
 */

#ifndef LORA_H_
#define LORA_H_

#include "utils.h"

typedef enum{
	RF_IDLE,
	RF_START_RX,
	RF_RX_IN_PROGRESS,
	RF_RX_TIMEOUT,
	RF_RX_DONE,
	RF_TX_START,
	RF_TX_IN_PROGRESS
} RF_stateMachine_t;

void LORA_ON();
void LORA_OFF();
void LORA_rst();
void LORA_Init();
void LORA_modeLORA();
void LORA_modeFSK();
void LORA_Send_Test_Packet();

uint8_t LORA_receive(uint32_t timestamp_ms);
uint8_t LORA_getRand();

#endif /* LORA_H_ */
