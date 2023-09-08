/*
 * TeleMetry.c
 *
 *  Created on: 10 sie 2021
 *      Author: b.moczala
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "servo.h"
#include "igniter.h"
#include "analog.h"
#include "StateMachine.h"
#include "TeleMetry.h"

void TM_HeartBeat(uint8_t * buffer_out){
	((TM_hearbeat_t *)buffer_out)->ID = 0;
	((TM_hearbeat_t *)buffer_out)->Vbat_10 = (uint8_t)(Analog_getVbat()*10.0f);

	((TM_hearbeat_t *)buffer_out)->mode 		 = SM_getMode();
	((TM_hearbeat_t *)buffer_out)->arm_state 	 = SM_getArmState();
	((TM_hearbeat_t *)buffer_out)->ign_state 	 = SM_getIgnState();
	((TM_hearbeat_t *)buffer_out)->mov_state 	 = SM_getMovState();
	((TM_hearbeat_t *)buffer_out)->abort_state 	 = SM_getAbortState();
	((TM_hearbeat_t *)buffer_out)->log_state 	 = SM_getLogState();

	((TM_hearbeat_t *)buffer_out)->ign1_state = IGN_getState(1);
	((TM_hearbeat_t *)buffer_out)->ign1_cont  = IGN1_check();
	((TM_hearbeat_t *)buffer_out)->ign2_state = IGN_getState(2);
	((TM_hearbeat_t *)buffer_out)->ign2_cont  = IGN2_check();
	((TM_hearbeat_t *)buffer_out)->servo1_pwr  = 0;	//------------------------------ dopisać
	((TM_hearbeat_t *)buffer_out)->servo23_pwr = 0;

	((TM_hearbeat_t *)buffer_out)->servo1 = (int8_t)Servo_getPercentage(1);
	((TM_hearbeat_t *)buffer_out)->servo2 = (int8_t)Servo_getPercentage(2);
	((TM_hearbeat_t *)buffer_out)->servo3 = (int8_t)Servo_getPercentage(3);
	((TM_hearbeat_t *)buffer_out)->crc = 0;
}
