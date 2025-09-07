/*
 * StateMachine.c
 *
 *  Created on: 20 sie 2021
 *      Author: bartek
 */


#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "BOARD.h"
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

static sm_state_t sm_state = STATE_IDLE;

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

	// Disable abort state to allow tank dump
	SM_setAbortState(0);

	// No ABORT - proceed further
	SM_setArmState(state_arm);
	SM_setTriggerState(state_trigger);
}

void SM_srv(uint32_t timestamp_ms){
	static uint32_t seq_start_ms = 0;

	// Handle Abort state
	if(SM_states_d.abort_state){
		Servo_MOV_close();	// Close main valve
		IGN_set(1, 0);		// Disable Igniter 1
		IGN_set(2, 0);		// Disable Igniter 2
		return;
	}

	switch(sm_state){
	case STATE_IDLE:
		// If syste not Armed - update start time and skip
		if(!SM_states_d.arm_state){
			seq_start_ms = timestamp_ms;
			return;
		}

		// If sequence not triggered - update start time and skip
		if(SM_states_d.trigger_state){
			sm_state = STATE_IGN;
			return;
		}

		seq_start_ms = timestamp_ms;
		break;

	case STATE_IGN_DELAY:
		// Igniter delay handler
		if((seq_start_ms + ign_delay) <= timestamp_ms){
			sm_state = STATE_IGN;
		}
		break;

	case STATE_IGN:
		IGN_set(1, 1);
		IGN_set(2, 1);
		sm_state = STATE_MOV_OPEN_DELAY;
		break;

	case STATE_MOV_OPEN_DELAY:
		if((seq_start_ms + ign_delay + mov_open_delay) <= timestamp_ms){
			sm_state = STATE_MOV_OPEN;
		}
		break;

	case STATE_MOV_OPEN:
		Servo_MOV_open();
		sm_state = STATE_MOV_CLOSE_DELAY;
		break;

	case STATE_MOV_CLOSE_DELAY:
		if((seq_start_ms + ign_delay + mov_open_delay + mov_close_delay) <= timestamp_ms){
			sm_state = STATE_MOV_CLOSE;
		}
		break;

	case STATE_MOV_CLOSE:
		Servo_MOV_close();
		sm_state = STATE_END;
		break;

	case STATE_END:
		if(!SM_states_d.arm_state){
			sm_state = STATE_IDLE;
		}
		break;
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

