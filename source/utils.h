/*
 * delay.h
 *
 *  Created on: 5 paź 2020
 *      Author: bartek
 */

#ifndef UTILS_H_
#define UTILS_H_
#include "MKL27Z4.h"

#define USE_PRINTF

#ifdef USE_PRINTF
#define DEBUG_PRINTF(x); printf(x);
#else
#define DEBUG_PRINTF(x);
#endif

void TimingDelay_Decrement();
void delay_ms(uint32_t nTime);
void SysTick_tickHandler();
uint32_t SysTick_getTimeMs();

#endif /* UTILS_H_ */
