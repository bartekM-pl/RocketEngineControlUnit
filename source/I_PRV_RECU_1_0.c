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
#include "MKL27Z4.h"
#include "fsl_sim.h"
#include "fsl_gpio.h"

#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"

#include "utils.h"
#include "led.h"
#include "analog.h"
#include "igniter.h"
#include "servo.h"
#include "lora.h"
#include "tasks.h"
#include "kplora.h"
#include "StateMachine.h"

static volatile uint8_t tmp = 0;

void SysTick_Handler() {
	SysTick_tickHandler();
	TimingDelay_Decrement();
	LED_srv();
}

uint32_t hash80to32(uint32_t a, uint32_t b, uint16_t c) {
	uint32_t hash = a;
	// Mix the first input
	hash ^= 0x85ebca6b; // XOR with a prime constant
	hash = (hash << 16) | (hash >> 16); // Rotate left by 16 bits

	// Mix the second input
	hash ^= b;
	hash *= 0xc2b2ae35; // Multiply by a prime constant

	// Mix the third input
	hash ^= c;
	hash *= 0x27d4eb2f; // Multiply by another prime constant

	// Final mix
	hash ^= (hash >> 16);
	hash *= 0x85ebca6b; // Another prime multiplication
	hash ^= (hash >> 13);

    return hash;
}

uint32_t uniqueId(){
	sim_uid_t id;
	uint32_t id32 = 0;

	SIM_GetUniqueId(&id);
	id32 = hash80to32(id.MH, id.ML, id.L);

	return id32;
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

    kplora_setOwnId(uniqueId());

    LORA_rst();

    LORA_Init();
    Servo_init();

    DEBUG_PRINTF("Hello World\n");

    IGN_set(1, 1);
    IGN_set(1, 0);
    IGN_set(2, 1);
    IGN_set(2, 0);
    LED_Pulse(1, 500);

//    boot_loader_start();

    while(1) {
    	// Meas tasks
    	Task_Analog();

    	// Comm. tasks
    	Task_RF_simple(SysTick_getTimeMs());

    	// Decision tasks
    	SM_srv(SysTick_getTimeMs());

    	// Execution tasks
    	Task_Servo();
    	Task_IGN();
	}
	return 0 ;
}
