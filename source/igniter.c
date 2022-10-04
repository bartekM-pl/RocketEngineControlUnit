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

#define IGN1_PORT GPIOE
#define IGN1_PIN  30
#define IGN2_PORT GPIOE
#define IGN2_PIN  0

#define IGN1_DET_PORT GPIOA
#define IGN1_DET_PIN  2
#define IGN2_DET_PORT GPIOA
#define IGN2_DET_PIN  1

static uint32_t periodic_timer = 0;
static uint16_t IGN1_counter = 0;
static uint16_t IGN2_counter = 0;

void IGN_srv(){
	if((periodic_timer+10) <= SysTick_getTimeMs()){
		periodic_timer = SysTick_getTimeMs();

		if(IGN_getState(1)){
			if(IGN1_counter < 3)
				IGN1_counter++;
			else{
				IGN_set(1, 0);
				IGN1_counter = 3;
			}
		}
		if((IGN1_counter > 2) && (IGN1_counter < 1000)){
			IGN1_counter++;
		}

		if(IGN_getState(2)){
			if(IGN2_counter < 3)
				IGN2_counter++;
			else{
				IGN_set(2, 0);
				IGN2_counter = 3;
			}
		}
		if((IGN2_counter > 2) && (IGN2_counter < 1000)){
			IGN2_counter++;
		}
	}
}

uint8_t IGN1_check(){
	if(!GPIO_PinRead(IGN1_DET_PORT, IGN1_DET_PIN))
		return 1;
	else
		return 0;
}

uint8_t IGN2_check(){
	if(!GPIO_PinRead(IGN2_DET_PORT, IGN2_DET_PIN))
		return 1;
	else
		return 0;
}

uint8_t IGN_getState(uint8_t ign_no){
	if(ign_no == 1){
		if(GPIO_PinRead(IGN1_PORT, IGN1_PIN)) return 1;
			else return 0;
	}

	else if(ign_no == 2){
		if(GPIO_PinRead(IGN2_PORT, IGN2_PIN)) return 1;
			else return 0;
	} else
		return 0;
}

void IGN_set(uint8_t ign_no, uint8_t state){
	if(ign_no == 1){
		if((IGN1_counter == 0) && state){
			GPIO_PinWrite(IGN1_PORT, IGN1_PIN, 1);
		} else if(state == 0){
			GPIO_PinWrite(IGN1_PORT, IGN1_PIN, 0);
			IGN2_counter = 0;
		}
	}

	if(ign_no == 2){
		if((IGN2_counter == 0) && state){
			GPIO_PinWrite(IGN2_PORT, IGN2_PIN, 1);
		} else if(state == 0){
			GPIO_PinWrite(IGN2_PORT, IGN2_PIN, 0);
			IGN2_counter = 0;
		}
	}
}

uint16_t IGN_getIGN1_cnt(){
	return IGN1_counter;
}

uint16_t IGN_getIGN2_cnt(){
	return IGN2_counter;
}
