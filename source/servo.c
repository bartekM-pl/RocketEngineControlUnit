/*
 * servo.c
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "fsl_gpio.h"
#include "peripherals.h"
#include "servo.h"

Servo_cfg_t Servo_cfg_d;
float servo1_percentage = 0.0f;
float servo2_percentage = 0.0f;
float servo3_percentage = 0.0f;

void Servo_init(){
	Servo_cfg_d.Servo1_open  = 2.0f;
	Servo_cfg_d.Servo1_close = 1.0f;
	Servo_cfg_d.Servo2_open  = 2.0f;
	Servo_cfg_d.Servo2_close = 1.0f;
	Servo_cfg_d.Servo3_open  = 2.0f;
	Servo_cfg_d.Servo3_close = 1.0f;

	Servo_MOV_close();
}

void Servo_setCfg(uint8_t servo_no, float open, float close){		//<<--------- dodać zapis konfiguracji do FLASH/EEPROM
	switch(servo_no){
		case 1:
			Servo_cfg_d.Servo1_open  = open;
			Servo_cfg_d.Servo1_close = close;
			break;

		case 2:
			Servo_cfg_d.Servo2_open  = open;
			Servo_cfg_d.Servo2_close = close;
			break;

		case 3:
			Servo_cfg_d.Servo3_open  = open;
			Servo_cfg_d.Servo3_close = close;
			break;

		default:
			break;
	}
}

void TPM_UpdatePwmDutycyclePrecise(TPM_Type *base,
                            tpm_chnl_t chnlNumber,
                            tpm_pwm_mode_t currentPwmMode,
                            float dutyCyclePercent)
{
    assert((int8_t)chnlNumber < FSL_FEATURE_TPM_CHANNEL_COUNTn(base));
    assert((uint8_t)chnlNumber < sizeof(base->CONTROLS) / sizeof(base->CONTROLS[0]));

    uint16_t cnv, mod;

    mod = (uint16_t)(base->MOD);

	cnv = (uint16_t)(((float)mod * dutyCyclePercent) / 100U);
	/* For 100% duty cycle */
	if (cnv >= mod)
	{
		cnv = mod + 1u;
	}

	base->CONTROLS[chnlNumber].CnV = cnv;
}
//Ch0 -> servo 2
//Ch1 -> servo 3
//Ch2 -> servo 1
void Servo_setPulse(uint8_t chan, float pulse_ms){
	chan = (chan+1)%3;
	float pwm = 5.0f*pulse_ms;
	TPM_UpdatePwmDutycyclePrecise(TPM0_PERIPHERAL, chan, kTPM_EdgeAlignedPwm, pwm);

	switch(chan){
			case 1:
				servo1_percentage = 100.0f * (pulse_ms - Servo_cfg_d.Servo1_close)
										   / (Servo_cfg_d.Servo1_open - Servo_cfg_d.Servo1_close);
				break;
			case 2:
				servo2_percentage = 100.0f * (pulse_ms - Servo_cfg_d.Servo2_close)
										   / (Servo_cfg_d.Servo2_open - Servo_cfg_d.Servo2_close);
				break;
			case 3:
				servo3_percentage = 100.0f * (pulse_ms - Servo_cfg_d.Servo3_close)
										   / (Servo_cfg_d.Servo3_open - Servo_cfg_d.Servo3_close);
				break;
		}
}

void Servo_MOV_open(){
	Servo_setPulse(1, Servo_cfg_d.Servo1_open);
}

void Servo_MOV_close(){
	Servo_setPulse(1, Servo_cfg_d.Servo1_close);
}

float Servo_getPercentage(uint8_t servo_no){
	switch(servo_no){
		case 1:
			return servo1_percentage;
		case 2:
			return servo2_percentage;
		case 3:
			return servo3_percentage;
	}
	return -1.0f;
}
