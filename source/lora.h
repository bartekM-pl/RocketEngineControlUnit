/*
 * lora.h
 *
 *  Created on: 5 paź 2020
 *      Author: bartek
 */

#ifndef LORA_H_
#define LORA_H_

//#include "LPS25HB.h"
//#include "gps.h"
#include "utils.h"

typedef union{
	uint8_t data[64];
	struct __attribute__((__packed__)){
		uint16_t packet_id;
		uint16_t id;
		uint16_t packet_no;
		uint32_t timestamp_ms;

		uint8_t vbat_10;

		int16_t accX_100;
		int16_t accY_100;
		int16_t accZ_100;

		int16_t gyroX_10;
		int16_t gyroY_10;
		int16_t gyroZ_10;

		float pressure;
		int16_t temp_100;

		int32_t lat;		//[1e-7 deg]
		int32_t lon;		//[1e-7 deg]
		int32_t alti_gps;	//Height above ellipsoid [- mm]
		int32_t speed;		//Ground Speed (2-D) [- mm/s]
		uint8_t sats;
		uint8_t fix;

		uint16_t crc;

		uint8_t redu[13];
	};
} lora_bin_packet_t;

typedef union{
	uint8_t data[64];
	struct __attribute__((__packed__)){
		uint16_t packet_id;
		uint16_t id;

		uint8_t vbat_10;

		int16_t altitude;

		int32_t lat;		//[1e-7 deg]
		int32_t lon;		//[1e-7 deg]

		uint8_t redu;
	};
} lora_binmin_packet_t;

typedef enum{
	RF_IDLE,
	RF_START_RX,
	RF_RX_IN_PROGRESS,
	RF_RX_TIMEOUT,
	RF_RX_DONE,
	RF_TX_START,
	RF_TX_IN_PROGRESS
} RF_stateMachine_t;

void LORA_ON();
void LORA_OFF();
void LORA_rst();
void LORA_Init();
void LORA_modeLORA();
void LORA_modeFSK();
void LORA_Send_Test_Packet();
//void LORA_Send_Bin_Packet(system_t * system, RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss);
//void LORA_Send_BinMin_Packet(system_t * system, RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss);
//void LORA_Send_FSK_Packet(RTC_t * time, LPS25HB_t * lps, GPSEntry * gnss);
uint8_t LORA_receive();

#endif /* LORA_H_ */
