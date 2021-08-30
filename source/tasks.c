/*
 * tasks.c
 *
 *  Created on: 18 gru 2020
 *      Author: bartek
 */

#include "MKL27Z4.h"
#include "servo.h"
#include "lora.h"
#include "igniter.h"
#include "analog.h"
#include "utils.h"
#include "tasks.h"

/*
void Task_sensors(system_t * system, LPS25HB_t * lps){
	LPS_update(lps);
	Analog_update(system);
}

void Task_GNSS(GPSEntry * gnss){

}

void Task_Flash(system_t * system, RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss){

}

void Task_RF(system_t * system, RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss){
	//LORA_Send_Test_Packet();
	//LORA_Send_Bin_Packet(system, time, lps, gnss);
	//LORA_Send_BinMin_Packet(system, time, lps, gnss);
	LORA_receive();
}
*/

void Task_Analog(){
	Analog_handler();
}

void Task_IGN(){
	IGN_srv();
}

void Task_RF_simple(){
	//LORA_Send_Test_Packet();
	//LORA_Send_Bin_Packet(system, time, lps, gnss);
	//LORA_Send_BinMin_Packet(system, time, lps, gnss);
	LORA_receive();
}

void Task_Servo(){
	Servo_srv();
}
