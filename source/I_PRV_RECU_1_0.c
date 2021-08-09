/*
 * Copyright 2016-2021 NXP
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * o Redistributions of source code must retain the above copyright notice, this list
 *   of conditions and the following disclaimer.
 *
 * o Redistributions in binary form must reproduce the above copyright notice, this
 *   list of conditions and the following disclaimer in the documentation and/or
 *   other materials provided with the distribution.
 *
 * o Neither the name of NXP Semiconductor, Inc. nor the names of its
 *   contributors may be used to endorse or promote products derived from this
 *   software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR
 * ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON
 * ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
 
/**
 * @file    I_PRV_RECU_1_0.c
 * @brief   Application entry point.
 */
#include <stdio.h>
#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"
#include "utils.h"
#include "led.h"
#include "fsl_gpio.h"
#include "analog.h"
#include "igniter.h"
#include "servo.h"
#include "MKL27Z4.h"

static volatile uint8_t tmp = 0;

void SysTick_Handler() {
	SysTick_tickHandler();
	TimingDelay_Decrement();
	LED_srv();
}

void ADC0_IRQHandler(){
	Analog_IRQ_handler();
}



void IGN_set(uint8_t ign_no, uint8_t state){
	if(ign_no == 1)
		GPIO_PinWrite(GPIOE, 0, state == 1);
	else if(ign_no == 2)
		GPIO_PinWrite(GPIOE, 30, state == 1);
}


int main(void) {
  	/* Init board hardware. */
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    SysTick_Config(CLOCK_GetFreq(kCLOCK_CoreSysClk) / 1000U);

    Servo_init();

    printf("Hello World\n");

    while(1) {

        	//Task_sensors(&system_d, &LPS25HB_d);				 //Press, IMU, Analog meas
        	//Task_GNSS(&GNSS_d);									 //GNSS receiver handler
        	//Task_RF(&system_d, &Time_d, &LPS25HB_d, &GNSS_d);	 //LORA TX & RX
        	//Task_Flash(&system_d, &Time_d, &LPS25HB_d, &GNSS_d); //Save data to Flash


    	LED_longPulse(1);
    	delay_ms(1000);
    	LED_longPulse(2);
		delay_ms(1000);


		Servo_MOV_open();
		delay_ms(1000);
		Servo_MOV_close();
		delay_ms(1000);

            __asm volatile ("nop");
        }
        return 0 ;
}
