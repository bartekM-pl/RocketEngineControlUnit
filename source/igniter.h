/*
 * igniter.h
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#ifndef IGNITER_H_
#define IGNITER_H_

void IGN_srv();
uint8_t IGN1_check();
uint8_t IGN2_check();
uint8_t IGN_getState(uint8_t ign_no);
void IGN_set(uint8_t ign_no, uint8_t state);

#endif /* IGNITER_H_ */
