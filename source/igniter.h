/*
 * igniter.h
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#ifndef IGNITER_H_
#define IGNITER_H_

uint8_t IGN_check();
uint8_t IGN_getState(uint8_t ign_no);
void IGN_set(uint8_t ign_no, uint8_t state);

#endif /* IGNITER_H_ */
