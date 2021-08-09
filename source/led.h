/*
 * led.h
 *
 *  Created on: 5 paź 2020
 *      Author: bartek
 */

#ifndef LED_H_
#define LED_H_

void LED_srv();
void LED_Pulse(uint8_t LED_no, uint16_t duration_ms);
void LED_shortPulse(uint8_t LED_no);
void LED_longPulse(uint8_t LED_no);

//void LED_RG(uint8_t en);
//void LED_W(uint8_t en);
//void LED_RG_Toggle();
//void LED_W_Toggle();


#endif /* LED_H_ */
