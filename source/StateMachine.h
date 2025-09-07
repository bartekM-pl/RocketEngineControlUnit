/*
 * StateMachine.h
 *
 *  Created on: 20 sie 2021
 *      Author: bartek
 */

#ifndef STATEMACHINE_H_
#define STATEMACHINE_H_
#include <stdbool.h>

typedef enum{
	SM_MODE_SAFE,
	SM_MODE_READY
}sm_mode_t;

typedef enum{
	STATE_IDLE,
	STATE_IGN_DELAY,
	STATE_IGN,
	STATE_MOV_OPEN_DELAY,
	STATE_MOV_OPEN,
	STATE_MOV_CLOSE_DELAY,
	STATE_MOV_CLOSE,
	STATE_END
} sm_state_t;

void SM_setState(bool state_abort, bool state_arm, bool state_trigger);
void SM_srv(uint32_t timestamp_ms);

sm_mode_t SM_getMode();
uint8_t SM_getArmState();
uint8_t SM_getAbortState();
uint8_t SM_getTriggerState();

void SM_setMode(sm_mode_t val);
void SM_setArmState(uint8_t val);
void SM_setAbortState(uint8_t val);
void SM_setTriggerState(uint8_t val);

#endif /* STATEMACHINE_H_ */
