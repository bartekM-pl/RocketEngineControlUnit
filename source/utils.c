/*
 * delay.c
 *
 *  Created on: 5 paź 2020
 *      Author: bartek
 */


#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "utils.h"

static volatile uint32_t systick_msCounter = 0;
static volatile uint32_t TimingDelay = 0;

void TimingDelay_Decrement() {
  if (TimingDelay != 0x00) {
    TimingDelay--;
  }
}

void SysTick_tickHandler(){
	TimingDelay_Decrement();
	systick_msCounter++;
}

void delay_ms(uint32_t nTime) {
  TimingDelay = nTime;

  while(TimingDelay != 0);
}

uint32_t SysTick_getTimeMs(){
	return systick_msCounter;
}
