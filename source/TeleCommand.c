/*
 * TeleCommand.c
 *
 *  Created on: 4 sie 2021
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "servo.h"
#include "igniter.h"
#include "StateMachine.h"
#include "TeleCommand.h"

#define TC_CS_SEED 0x12

void TC_parser_CMDMINI(uint8_t * buf);
void TC_parser_CMDFS(uint8_t * buf);
void TC_parser_CMDMC(uint8_t * buf);
void TC_parser_CFG  (uint8_t * buf);

uint8_t TC_frameCheck(uint8_t * buf, uint8_t len);

void TC_parser(uint8_t * buf, uint8_t len){
	if(!TC_frameCheck(buf, len))
			return;

	if((len == 3) && ((*buf) == 0xAA))		//Command frame - full state
		TC_parser_CMDMINI(buf);

	if((len == 4) && ((*buf) == 0x11))		//Command frame - full state
		TC_parser_CMDFS(buf);

	else if((len == 6) && ((*buf) == 0x21))	//Command frame - manual control
		TC_parser_CMDMC(buf);

	else if((len == 6) && ((*buf) == 0x31))	//Config frame
		TC_parser_CFG(buf);
}

void TC_parser_CMDMINI(uint8_t * buf){
	//Jeśli jest zawleczka
	if(SM_getMode() == SM_MODE_SAFE){
		return;
	}
	//Jeśli jest ABORT to zamykaj
	if(((tc_CMDMINI_t *)buf)->abort_state){
		Servo_MOV_close();
		IGN_set(2, 0);
		//IGN_set(1, 0);
		SM_setIgnState(0);
		SM_setMovState(0);
		SM_setAbortState(1);
	}
	// Nie ma ABORTu i można działać
	else {
		if(((tc_CMDMINI_t *)buf)->arm_state){
			SM_setArmState(1);
			//IGN_set(2, ((tc_CMDMINI_t *)buf)->ign_state == 1);
			SM_setIgnState(1);
			(((tc_CMDMINI_t *)buf)->mov_state) ? Servo_MOV_open() : Servo_MOV_close();
			IGN_set(2, (((tc_CMDMINI_t *)buf)->mov_state));
			SM_setMovState(((tc_CMDMINI_t *)buf)->mov_state);
		} else {
			IGN_set(2, 0);
			SM_setIgnState(0);
			SM_setArmState(0);
		}
	}
}

void TC_parser_CMDFS(uint8_t * buf){
	//((tc_CMDFS_t *)buf)->mode;

	//((tc_CMDFS_t *)buf)->counter_state;
	//((tc_CMDFS_t *)buf)->abort_state;
	//((tc_CMDFS_t *)buf)->log_state;

	if(((tc_CMDFS_t *)buf)->arm_state){
		//IGN_set(1, ((tc_CMDFS_t *)buf)->IGN1_state == 1);
		IGN_set(1, ((tc_CMDFS_t *)buf)->IGN2_state == 1);			//<<<------------ do współpracy z pilotem
		IGN_set(2, ((tc_CMDFS_t *)buf)->IGN2_state == 1);

		(((tc_CMDFS_t *)buf)->servo1_state) ? Servo_MOV_open() : Servo_MOV_close();
		//((tc_CMDFS_t *)buf)->servo2_state;
		//((tc_CMDFS_t *)buf)->servo3_state;
	} else {
		Servo_MOV_close();
	}
}

void TC_parser_CMDMC(uint8_t * buf){
	((tc_CMDMC_t *)buf)->IGN1_state;
	((tc_CMDMC_t *)buf)->IGN2_state;

	((tc_CMDMC_t *)buf)->servo1_pwr;
	((tc_CMDMC_t *)buf)->servo23_pwr;
	((tc_CMDMC_t *)buf)->servo1;
	((tc_CMDMC_t *)buf)->servo2;
	((tc_CMDMC_t *)buf)->servo3;
}

void TC_parser_CFG(uint8_t * buf){
	((tc_CFG_t *)buf)->time_to_start_1s;
	((tc_CFG_t *)buf)->time_ign_to_mov_100ms;

	Servo_setCfg(1, ((tc_CFG_t *)buf)->servo1_max, ((tc_CFG_t *)buf)->servo1_min);
	Servo_setCfg(2, ((tc_CFG_t *)buf)->servo2_max, ((tc_CFG_t *)buf)->servo2_min);
	Servo_setCfg(3, ((tc_CFG_t *)buf)->servo3_max, ((tc_CFG_t *)buf)->servo3_min);
}

uint8_t TC_frameCheck(uint8_t * buf, uint8_t len){
	uint8_t res = TC_CS_SEED;
	for(uint8_t i=0; i<len; i++){
		res ^= *(buf++);
	}

	return res == 0;
}


