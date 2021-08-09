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

void Servo_init(){
	Servo_cfg_d.Servo1_open  = 2.0f;
	Servo_cfg_d.Servo1_close = 1.0f;
	Servo_cfg_d.Servo2_open  = 2.0f;
	Servo_cfg_d.Servo2_close = 1.0f;
	Servo_cfg_d.Servo3_open  = 2.0f;
	Servo_cfg_d.Servo3_close = 1.0f;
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
void Servo_setPos(uint8_t chan, float pos){
	float pwm = 5.0f + 0.05f*pos;
	TPM_UpdatePwmDutycyclePrecise(TPM0_PERIPHERAL, chan, kTPM_EdgeAlignedPwm, pwm);
}

void Servo_setPulse(uint8_t chan, float pulse_ms){
	chan = (chan+1)%3;
	float pwm = 5.0f*pulse_ms;
	TPM_UpdatePwmDutycyclePrecise(TPM0_PERIPHERAL, chan, kTPM_EdgeAlignedPwm, pwm);
}

void Servo_MOV_open(){
	Servo_setPulse(1, Servo_cfg_d.Servo1_open);
}

void Servo_MOV_close(){
	Servo_setPulse(1, Servo_cfg_d.Servo1_close);
}
