/*
 * tasks.h
 *
 *  Created on: 18 gru 2020
 *      Author: bartek
 */

#ifndef TASKS_H_
#define TASKS_H_

//void Task_sensors(system_t * system, LPS25HB_t * lps);
//void Task_GNSS(GPSEntry * gnss);
//void Task_RF(system_t * system, RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss);
//void Task_Flash(system_t * system, RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss);

void Task_Analog();
void Task_IGN();
void Task_RF_simple(uint32_t timestamp_ms);
void Task_Servo();

#endif /* TASKS_H_ */
