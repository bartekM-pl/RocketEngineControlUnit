/*
 * StateMachine.h
 *
 *  Created on: 20 sie 2021
 *      Author: bartek
 */

#ifndef STATEMACHINE_H_
#define STATEMACHINE_H_

typedef enum{
	SM_MODE_SAFE,
	SM_MODE_READY
}sm_mode_t;

uint8_t SM_getMode();
uint8_t SM_getArmState();
uint8_t SM_getIgnState();
uint8_t SM_getMovState();
uint8_t SM_getAbortState();
uint8_t SM_getLogState();

void SM_setMode(sm_mode_t val);
void SM_setArmState(uint8_t val);
void SM_setIgnState(uint8_t val);
void SM_setMovState(uint8_t val);
void SM_setAbortState(uint8_t val);
void SM_setLogState(uint8_t val);

#endif /* STATEMACHINE_H_ */
