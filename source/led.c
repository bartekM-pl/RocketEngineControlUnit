/*
 * led.c
 *
 *  Created on: 5 paź 2020
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "fsl_gpio.h"
#include "led.h"

void LED_RG(uint8_t en){
	GPIO_PinWrite(GPIOB, 1, en == 1);
}

void LED_W(uint8_t en){
	GPIO_PinWrite(GPIOA, 20, en == 1);
}

void LED_RG_Toggle(){
	GPIO_PinWrite(GPIOB, 1, GPIO_PinRead(GPIOB, 1)?0:1);
}

void LED_W_Toggle(){
	GPIO_PinWrite(GPIOA, 20, GPIO_PinRead(GPIOA, 20)?0:1);
}


