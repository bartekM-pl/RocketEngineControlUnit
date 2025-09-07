/*
 * analog.c
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "peripherals.h"
#include "BOARD.h"
#include "analog.h"

static float Vbat = 0.0f;
static float Vbat_pin = 0.0f;

float Analog_getVbat(){
	return Vbat;
}

uint8_t Analog_getPin(){
	return 0; //((Vbat_pin < 1.0f) && (Vbat_pin > 0.25f))?1:0;
}

void Analog_setVbat(uint32_t val){
	Vbat = 11.0f * (float)val * 3.3f / 65536.0f;	//11x bo dzielnik 1:11,   3.3f bo 3.3V Vref,    65536.0f bo 16bit
	Vbat_pin = Vbat;

	if(Vbat < 1.0f){
		Vbat = 0.0f;
	}
//	if((Vbat < 1.0f) && (Vbat > 0.25f))
//		Vbat = Vbat*10.62f;	//dokładnie 10.0909099...
}

void Analog_handler(){
	Analog_setVbat(ADC16_GetChannelConversionValue(ADC0, 0U));	//zrobić zmianę kanału i sprawdzenie aktualnego

	asm("nop");
}

