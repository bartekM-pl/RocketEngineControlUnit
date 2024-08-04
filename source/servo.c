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
#include "utils.h"
#include "igniter.h"
#include "servo.h"

#define PWR1_EN_PORT GPIOA
#define PWR1_EN_PIN  4
#define PWR2_EN_PORT GPIOB
#define PWR2_EN_PIN  1

void TPM_UpdatePwmDutycyclePrecise(TPM_Type *base,
                            tpm_chnl_t chnlNumber,
                            tpm_pwm_mode_t currentPwmMode,
                            float dutyCyclePercent);

static Servo_cfg_t Servo_cfg_d;
static float servo1_percentage = 0.0f;
static float servo2_percentage = 0.0f;
static float servo3_percentage = 0.0f;
static float servo1_pulse = 0.0f;
static float servo2_pulse = 0.0f;
static float servo3_pulse = 0.0f;
static float servo1_lastDir = 0;
static float servo2_lastDir = 0;
static float servo3_lastDir = 0;

static uint32_t periodic_timer = 0;
static uint16_t servo1_counter = 1000;
static uint16_t servo2_counter = 1000;
static uint16_t servo3_counter = 1000;

void Servo_init(){
	Servo_cfg_d.Servo1_open  = 2.35f;//2.5f;
	Servo_cfg_d.Servo1_close = 1.47f;//0.5f;

	Servo_cfg_d.Servo2_open  = 2.30f;
	Servo_cfg_d.Servo2_close = 1.42f;

	Servo_cfg_d.Servo3_open  = 2.4f;
	Servo_cfg_d.Servo3_close = 0.5f;

	servo1_pulse = Servo_cfg_d.Servo1_close;
	servo2_pulse = Servo_cfg_d.Servo2_close;
	servo3_pulse = Servo_cfg_d.Servo3_close;

	//Servo_MOV_close();
}

void Servo_srv(){
	if((periodic_timer+10) <= SysTick_getTimeMs()){
		periodic_timer = SysTick_getTimeMs();

		if(servo1_counter < 300){
			servo1_counter++;
//			} else if(servo1_counter == 300){
//				servo1_counter++;
//				TPM_UpdatePwmDutycyclePrecise(TPM0_PERIPHERAL, (1+1)%3, kTPM_EdgeAlignedPwm,
//													5.0f*(servo1_pulse+0.15f*servo1_lastDir));
//			} else if(servo1_counter < 400){
//				servo1_counter++;
		} else if(servo1_counter == 300){
			servo1_counter++;
			Servo_Dis(1);
		}


		if(servo2_counter < 300){
			servo2_counter++;
//			} else if(servo2_counter == 300){
//				servo2_counter++;
//				TPM_UpdatePwmDutycyclePrecise(TPM0_PERIPHERAL, (1+2)%3, kTPM_EdgeAlignedPwm,
//													5.0f*(servo2_pulse+0.15f*servo2_lastDir));
//			} else if(servo2_counter < 400){
//				servo2_counter++;
		} else if(servo2_counter == 300){
			servo2_counter++;
			Servo_Dis(2);
		}
	}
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
	uint8_t pos_update = 0;

	switch(chan){
			case 1:
				if(pulse_ms != servo1_pulse){
					pos_update = 1;
					servo1_counter = 0;
					servo1_lastDir = (pulse_ms > servo1_pulse)?(-1.0f):(1.0f);
					servo1_pulse = pulse_ms;
					servo1_percentage = 100.0f * (pulse_ms - Servo_cfg_d.Servo1_close)
									   / (Servo_cfg_d.Servo1_open - Servo_cfg_d.Servo1_close);
				}
				break;
			case 2:
				if(pulse_ms != servo2_pulse){
					pos_update = 1;
					servo2_counter = 0;
					servo2_lastDir = (pulse_ms > servo2_pulse)?(-1.0f):(1.0f);
					servo2_pulse = pulse_ms;
					servo2_percentage = 100.0f * (pulse_ms - Servo_cfg_d.Servo2_close)
									   / (Servo_cfg_d.Servo2_open - Servo_cfg_d.Servo2_close);
				}
				break;
			case 3:
				if(pulse_ms != servo3_pulse){
					pos_update = 1;
					servo3_counter = 0;
					servo3_lastDir = (pulse_ms > servo3_pulse)?(-1.0f):(1.0f);
					servo3_pulse = pulse_ms;
					servo3_percentage = 100.0f * (pulse_ms - Servo_cfg_d.Servo3_close)
									   / (Servo_cfg_d.Servo3_open - Servo_cfg_d.Servo3_close);
				}
				break;
		}

		if(pos_update){
			float pwm = 5.0f*pulse_ms;
			Servo_En(chan);
			TPM_UpdatePwmDutycyclePrecise(TPM0_PERIPHERAL, (chan+1)%3, kTPM_EdgeAlignedPwm, pwm);
		}

}

void Servo_MOV_open(){
	if(IGN_getIGN2_cnt() < 50)		//65->1000ms, 55->???ms, don't know why but 65*10ms gives 1000ms...
		return;
	Servo_setPulse(1, Servo_cfg_d.Servo1_open);
	Servo_setPulse(2, Servo_cfg_d.Servo2_open);
}

void Servo_MOV_close(){
	Servo_setPulse(1, Servo_cfg_d.Servo1_close);
	Servo_setPulse(2, Servo_cfg_d.Servo2_close);
}

void Servo_MOV_set(uint8_t state){
	if(state){
		if(IGN_getIGN2_cnt() < 50)		//65->1000ms, 55->???ms, don't know why but 65*10ms gives 1000ms...
			return;
		Servo_setPulse(1, Servo_cfg_d.Servo1_open);
		Servo_setPulse(2, Servo_cfg_d.Servo2_open);
	}
	else {
		Servo_setPulse(1, Servo_cfg_d.Servo1_close);
		Servo_setPulse(2, Servo_cfg_d.Servo2_close);
	}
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

void Servo_En(uint8_t chan){
	if(chan == 1)
		GPIO_PinWrite(PWR1_EN_PORT, PWR1_EN_PIN, 1);
	else
		GPIO_PinWrite(PWR2_EN_PORT, PWR2_EN_PIN, 1);
}

void Servo_Dis(uint8_t chan){
		TPM_UpdatePwmDutycyclePrecise(TPM0_PERIPHERAL, (chan+1)%3, kTPM_EdgeAlignedPwm, 0);

		if(chan == 1)
			GPIO_PinWrite(PWR1_EN_PORT, PWR1_EN_PIN, 0);
		else
			GPIO_PinWrite(PWR2_EN_PORT, PWR2_EN_PIN, 0);
}
