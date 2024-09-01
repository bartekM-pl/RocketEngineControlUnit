/*
 * StateMachine.c
 *
 *  Created on: 20 sie 2021
 *      Author: bartek
 */


#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "servo.h"
#include "igniter.h"
#include "analog.h"
#include "StateMachine.h"

struct {
	sm_mode_t mode;
	uint8_t arm_state   	: 1;
	uint8_t trigger_state 	: 1;
	uint8_t abort_state 	: 1;
} SM_states_d;

static uint32_t ign_delay = 0;
static uint32_t mov_open_delay = 1000;
static uint32_t mov_close_delay = 10000;

void SM_setState(bool state_abort, bool state_arm, bool state_trigger){
	// Check ABORT state - disable all immediately and lock
	if(state_abort){
		SM_setAbortState(1);
		Servo_MOV_close();
		IGN_set(1, 0);
		IGN_set(2, 0);
		return;
	}
	// Do NOT add SM_setAbortState(0) !!! This is intentional!

	// No ABORT - proceed further
	SM_setArmState(state_arm);
	SM_setTriggerState(state_trigger);
}

void SM_srv(uint32_t timestamp_ms){
	static uint32_t seq_start_ms = 0;
	static bool seq_in_progress = false;

	// Handle Abort state
	if(SM_states_d.abort_state){
		Servo_MOV_close();	// Close main valve
		IGN_set(1, 0);		// Disable Igniter 1
		IGN_set(2, 0);		// Disable Igniter 2
		return;
	}

	// If syste not Armed - update start time and skip
	if(!SM_states_d.arm_state){
		seq_start_ms = timestamp_ms;
		if(seq_in_progress == true){
			seq_in_progress = false;
			Servo_MOV_close();	// Close main valve
			IGN_set(1, 0);		// Disable Igniter 1
			IGN_set(2, 0);		// Disable Igniter 2
		}
		return;
	}

	// If sequence not triggered - update start time and skip
	if(!SM_states_d.trigger_state){
		seq_start_ms = timestamp_ms;
		return;
	}

	/* System Armed - execute state machine */
	seq_in_progress = true;

	// Igniter delay handler
	if((seq_start_ms + ign_delay) <= timestamp_ms){
		IGN_set(1, 1);
		IGN_set(2, 1);
	}
	else {
		return;
	}

	// MOV open delay handler
	if((seq_start_ms + ign_delay + mov_open_delay) <= timestamp_ms){
		Servo_MOV_open();
	}
	else {
		return;
	}

	// MOV close delay handler
	if((seq_start_ms + ign_delay + mov_open_delay + mov_close_delay) <= timestamp_ms){
		Servo_MOV_close();
		seq_in_progress = false;
	}
	else {
		return;
	}
}

sm_mode_t SM_getMode(){
	//return SM_states_d.mode;
	return Analog_getPin()?SM_MODE_SAFE:SM_MODE_READY;	//TODO coś z tym zrobić
}

uint8_t SM_getArmState(){
	return SM_states_d.arm_state;
}

uint8_t SM_getAbortState(){
	return SM_states_d.abort_state;
}

uint8_t SM_getTriggerState(){
	return SM_states_d.trigger_state;
}

void SM_setMode(sm_mode_t val){
	SM_states_d.mode = val?1:0;
}

void SM_setArmState(uint8_t val){
	SM_states_d.arm_state = val?1:0;
}

void SM_setAbortState(uint8_t val){
	SM_states_d.abort_state = val?1:0;
}

void SM_setTriggerState(uint8_t val){
	SM_states_d.trigger_state = val?1:0;
}

