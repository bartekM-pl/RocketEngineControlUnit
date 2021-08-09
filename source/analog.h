/*
 * analog.h
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#ifndef ANALOG_H_
#define ANALOG_H_

float Analog_getVbat();
float Analog_getIGN();
void Analog_IRQ_handler();

#endif /* ANALOG_H_ */
