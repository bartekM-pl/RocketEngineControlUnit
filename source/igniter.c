/*
 * igniter.c
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "fsl_gpio.h"
#include "analog.h"
#include "utils.h"
#include "igniter.h"

static uint32_t periodic_timer = 0;
static uint16_t IGN1_counter = 0;
static uint16_t IGN2_counter = 0;

void IGN_srv(){
	if((periodic_timer+10) <= SysTick_getTimeMs()){
		periodic_timer = SysTick_getTimeMs();

		if(IGN_getState(2)){
			if(IGN2_counter < 10)
				IGN2_counter++;
			else{
				IGN_set(2, 0);
				IGN2_counter = 10;
			}
		}
	}
}

uint8_t IGN_check(){
	if(Analog_getIGN() < 2.0f) return 1;
	else return 0;
}

uint8_t IGN_getState(uint8_t ign_no){
	if(ign_no == 1){
		if(GPIO_PinRead(GPIOE, 30)) return 1;
			else return 0;
	}

	else if(ign_no == 2){
		if(GPIO_PinRead(GPIOE, 0)) return 1;
			else return 0;
	} else
		return 0;
}

void IGN_set(uint8_t ign_no, uint8_t state){
	if(ign_no == 2){
		if((IGN2_counter == 0) && state){
			GPIO_PinWrite(GPIOE, 0, 1);
		} else if(state == 0){
			GPIO_PinWrite(GPIOE, 0, 0);
			IGN2_counter = 0;
		}
	}

	else if(ign_no == 1)
		GPIO_PinWrite(GPIOE, 30, state == 1);
}
