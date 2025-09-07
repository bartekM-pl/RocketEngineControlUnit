/*
 * servo.h
 *
 *  Created on: 9 sie 2021
 *      Author: bartek
 */

#ifndef SERVO_H_
#define SERVO_H_

#ifdef SERVO_SUPPORT
#define PWR1_EN_GPIO BOARD_INITPINS_PWR_EN_GPIO
#define PWR1_EN_PIN  BOARD_INITPINS_PWR_EN_PIN
#define PWR2_EN_GPIO BOARD_INITPINS_PWR2_EN_GPIO
#define PWR2_EN_PIN  BOARD_INITPINS_PWR2_EN_PIN
#endif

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
void Servo_MOV_open();
void Servo_MOV_close();
void Servo_MOV_set(uint8_t state);
float Servo_getPercentage(uint8_t servo_no);
void Servo_En(uint8_t chan);
void Servo_Dis(uint8_t chan);


#endif /* SERVO_H_ */
