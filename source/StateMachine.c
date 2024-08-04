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
	uint8_t arm_state   : 1;
	uint8_t ign_state   : 1;
	uint8_t mov_state   : 1;
	uint8_t abort_state : 1;
	uint8_t log_state   : 1;
} SM_states_d;

sm_mode_t SM_getMode(){
	//return SM_states_d.mode;
	return Analog_getPin()?SM_MODE_SAFE:SM_MODE_READY;	//TODO coś z tym zrobić
}

uint8_t SM_getArmState(){
	return SM_states_d.arm_state;
}

uint8_t SM_getIgnState(){
	return SM_states_d.ign_state;
}

uint8_t SM_getMovState(){
	return SM_states_d.mov_state;
}

uint8_t SM_getAbortState(){
	return SM_states_d.abort_state;
}

uint8_t SM_getLogState(){
	return SM_states_d.log_state;
}

void SM_setMode(sm_mode_t val){
	SM_states_d.mode = val?1:0;
}

void SM_setArmState(uint8_t val){
	SM_states_d.arm_state = val?1:0;
}

void SM_setIgnState(uint8_t val){
	SM_states_d.ign_state = val?1:0;
}

void SM_setMovState(uint8_t val){
	SM_states_d.mov_state = val?1:0;
}

void SM_setAbortState(uint8_t val){
	SM_states_d.abort_state = val?1:0;
}

void SM_setLogState(uint8_t val){
	SM_states_d.log_state = val?1:0;
}
