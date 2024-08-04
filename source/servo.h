/*
 * servo.h
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#ifndef SERVO_H_
#define SERVO_H_

typedef struct{
	float Servo1_open;
	float Servo1_close;
	float Servo2_open;
	float Servo2_close;
	float Servo3_open;
	float Servo3_close;
} Servo_cfg_t;


void Servo_init();
void Servo_srv();
void Servo_setCfg(uint8_t servo_no, float open, float close);
void Servo_setPulse(uint8_t chan, float pulse_ms);
void Servo_MOV_open();
void Servo_MOV_close();
void Servo_MOV_set(uint8_t state);
float Servo_getPercentage(uint8_t servo_no);
void Servo_En(uint8_t chan);
void Servo_Dis(uint8_t chan);


#endif /* SERVO_H_ */
