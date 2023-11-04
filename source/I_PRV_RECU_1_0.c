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
#include "lora.h"
#include "tasks.h"
#include "MKL27Z4.h"

static volatile uint8_t tmp = 0;

void SysTick_Handler() {
	SysTick_tickHandler();
	TimingDelay_Decrement();
	LED_srv();
}


void __attribute__ ((noreturn)) reset_mcu( void )
{
	/*
	* A DSB is required before generating self-reset to ensure all
	* outstanding transfers are completed. The use of the CPSID I
	* instruction is optional.
	*/
	__disable_irq();
	 __asm__ __volatile__ ("dsb");

	NVIC_SystemReset();
}

void boot_loader_start( void )
{
	RCM->FM = RCM_FM_FORCEROM_MASK; /* Force next reset to jump to Bootloader ROM, */
	reset_mcu(); /* now be the next reset */

	for(;;) {} /* Pacify the compiler about returning from a no return function */
}


int main(void) {
  	/* Init board hardware. */
    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    SysTick_Config(CLOCK_GetFreq(kCLOCK_CoreSysClk) / 1000U);

    LORA_rst();

    LORA_Init();
    Servo_init();

    printf("Hello World\n");

    IGN_set(1, 1);
    IGN_set(1, 0);
    IGN_set(2, 1);
    IGN_set(2, 0);
    LED_Pulse(1, 500);

//    boot_loader_start();

    while(1) {
    	Task_Analog();
    	Task_RF_simple();
    	Task_Servo();
    	Task_IGN();

            __asm volatile ("nop");
        }
        return 0 ;
}
