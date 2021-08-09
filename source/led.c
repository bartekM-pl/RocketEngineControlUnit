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

static uint16_t LED1 = 0;
static uint16_t LED2 = 0;

void LED_srv(){
	if(LED1){
		LED1--;
		GPIO_PinWrite(GPIOA, 20, 0);
	} else {
		GPIO_PinWrite(GPIOA, 20, 1);
	}

	if(LED2){
		LED2--;
		GPIO_PinWrite(GPIOB, 1, 0);
	} else {
		GPIO_PinWrite(GPIOB, 1, 1);
	}
}

void LED_Pulse(uint8_t LED_no, uint16_t duration_ms){
	if(LED_no == 1) LED1 = duration_ms;
	else if(LED_no == 2) LED2 = duration_ms;
}

void LED_shortPulse(uint8_t LED_no){
	LED_Pulse(LED_no, 100);
}

void LED_longPulse(uint8_t LED_no){
	LED_Pulse(LED_no, 400);
}

//void LED_RG(uint8_t en){
//	GPIO_PinWrite(GPIOB, 1, en == 1);
//}
//
//void LED_W(uint8_t en){
//	GPIO_PinWrite(GPIOA, 20, en == 1);
//}
//
//void LED_RG_Toggle(){
//	GPIO_PinWrite(GPIOB, 1, GPIO_PinRead(GPIOB, 1)?0:1);
//}
//
//void LED_W_Toggle(){
//	GPIO_PinWrite(GPIOA, 20, GPIO_PinRead(GPIOA, 20)?0:1);
//}
//

