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
#include "analog.h"

static float Vign = 0.0f;
static float Vbat = 0.0f;
static float Vbat_pin = 0.0f;

static uint8_t channel_active = 0;

float Analog_getVbat(){
	return Vbat;
}

uint8_t Analog_getPin(){
	return ((Vbat_pin < 1.0f) && (Vbat_pin > 0.25f))?1:0;
}

float Analog_getIGN(){
	return Vign;
}

void Analog_setVbat(uint32_t val){
	Vbat = 11.0f * (float)val * 3.3f / 65536.0f;	//2x bo dzielnik 1:11,   3.0f bo 3V Vref,    65536.0f bo 16bit
	Vbat_pin = Vbat;
	if((Vbat < 1.0f) && (Vbat > 0.25f))
		Vbat = Vbat*10.62f;	//dokładnie 10.0909099...
}

void Analog_setIGN(uint32_t val){
	Vign = 2.0f * (float)val * 3.0f / 65536.0f;	//2x bo dzielnik 1:2,   3.0f bo 3V Vref,    65536.0f bo 16bit
}

void Analog_handler(){
	adc16_channel_config_t ADC0_channelsConfig[2] = {
	  {
	    .channelNumber = 8U,
	    .enableDifferentialConversion = false,
	    .enableInterruptOnConversionCompleted = false,
	  },
	  {
	    .channelNumber = 23U,
	    .enableDifferentialConversion = false,
	    .enableInterruptOnConversionCompleted = false,
	  }
	};

	if(!ADC16_GetChannelStatusFlags(ADC0, 0U)){
		return;
	}

	channel_active = (channel_active+1) % 2;

	switch(channel_active){
	case 0:
		Analog_setVbat(ADC16_GetChannelConversionValue(ADC0, 0U));	//zrobić zmianę kanału i sprawdzenie aktualnego
		ADC16_SetChannelConfig(ADC0_PERIPHERAL, ADC0_CH0_CONTROL_GROUP, &ADC0_channelsConfig[1]);
		break;

	case 1:
		Analog_setIGN(ADC16_GetChannelConversionValue(ADC0, 0U));
		ADC16_SetChannelConfig(ADC0_PERIPHERAL, ADC0_CH0_CONTROL_GROUP, &ADC0_channelsConfig[0]);
		break;

	default:
		break;
	}

	asm("nop");
}

