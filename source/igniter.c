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
#include "igniter.h"

uint8_t IGN_check(){
	if(Analog_getIGN() < 2.0f) return 1;
	else return 0;
}

uint8_t IGN_getState(uint8_t ign_no){
	if(ign_no == 1){
		if(GPIO_PinRead(GPIOE, 0)) return 1;
			else return 0;
	}

	else if(ign_no == 2){
		if(GPIO_PinRead(GPIOE, 30)) return 1;
			else return 0;
	} else
		return 0;
}

void IGN_set(uint8_t ign_no, uint8_t state){
	if(ign_no == 2)
		GPIO_PinWrite(GPIOE, 0, state == 1);
	else if(ign_no == 1)
		GPIO_PinWrite(GPIOE, 30, state == 1);
}
