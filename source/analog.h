/*
 * analog.h
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#ifndef ANALOG_H_
#define ANALOG_H_

float Analog_getVbat();
uint8_t Analog_getPin();
float Analog_getIGN();
void Analog_handler();

#endif /* ANALOG_H_ */
