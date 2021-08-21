/*
 * delay.h
 *
 *  Created on: 5 paź 2020
 *      Author: bartek
 */

#ifndef UTILS_H_
#define UTILS_H_
#include "MKL27Z4.h"

typedef struct{
	uint32_t timestamp_ms;
	uint16_t timestamp_s;
} RTC_t;

typedef struct{
	uint16_t vbat_1000;	//Vbat*1000
	struct{
		uint8_t GPS_PWR : 1;
		uint8_t RF_PWR  : 1;
		uint8_t LOG_ON  : 1;
		uint8_t REDU	: 1;
		uint8_t STATE	: 4;
	} flags;		//system flags
} system_t;

void TimingDelay_Decrement();
void delay_ms(uint32_t nTime);
void SysTick_tickHandler();
uint32_t SysTick_getTimeMs();

#endif /* UTILS_H_ */
