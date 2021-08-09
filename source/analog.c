/*
 * analog.c
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "analog.h"

static float Vign = 0.0f;
static float Vbat = 0.0f;

float Analog_getVbat(){
	return Vbat;
}

float Analog_getIGN(){
	return Vign;
}

void Analog_setVbat(uint32_t val){
	Vbat = 2.0f * (float)val * 3.0f / 65536.0f;	//2x bo dzielnik 1:2,   3.0f bo 3V Vref,    65536.0f bo 16bit

	if((Vbat < 1.0f) && (Vbat > 0.25f))
		Vbat = Vbat*10.1f;	//dokładnie 10.0909099...
}

void Analog_setIGN(uint32_t val){
	Vign = 2.0f * (float)val * 3.0f / 65536.0f;	//2x bo dzielnik 1:2,   3.0f bo 3V Vref,    65536.0f bo 16bit
}

void Analog_IRQ_handler(){
	if(0) Analog_setVbat(ADC16_GetChannelConversionValue(ADC0, 0U));	//zrobić zmianę kanału i sprawdzenie aktualnego
	if(0) Analog_setIGN(ADC16_GetChannelConversionValue(ADC0, 0U));
}

