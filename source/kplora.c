/*
 * TeleCommand.c
 *
 *  Created on: 4 sie 2021
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "BOARD.h"
#include "servo.h"
#include "igniter.h"
#include "StateMachine.h"
#include "analog.h"
#include "encryption.h"
#include "crc.h"
#include "kplora.h"

uint8_t kplora_parser_PACKET_RECU_TC		(float RSSI, uint8_t * buf);
void kplora_parser_PACKET_RECU_TM		(float RSSI, uint8_t * buf);
void kplora_parser_PACKET_RECU_CFG		(float RSSI, uint8_t * buf);

#define WEAK __attribute__ ((weak))
WEAK void kplora_parser_PACKET_LEGACY_FULL	(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_TRACKER		(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_SENSORS		(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_ADCS			(float RSSI, uint8_t * buf);
WEAK uint8_t kplora_parser_PACKET_RECU_TC		(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_RECU_TM		(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_RECU_CFG		(float RSSI, uint8_t * buf);

static volatile uint32_t own_id = 0;
static volatile uint16_t own_short_id = 0;
static volatile uint16_t KPLORA_packetCounter = 0;

void kplora_setOwnId(uint32_t id){
	own_id = id;
	own_short_id = id & 0xFFFF;

	uint64_t enc_key = ((uint64_t)id<<32) | id;
	Encryption_init(enc_key);
}

uint8_t kplora_packet_parser(uint8_t * buf, uint8_t len, float RSSI){
	uint8_t ret = 0;
	kppacket_header_t * pHeader   = (kppacket_header_t*)buf;

	if(pHeader->dest_id != own_short_id){
		return 0;
	}

	//Telemetry frame - full state
	if((pHeader->packet_id.msg_type) == PACKET_LEGACY_FULL)
		kplora_parser_PACKET_LEGACY_FULL(RSSI, buf);

	//Tracker frame - full state retransmitted
	if((pHeader->packet_id.msg_type) == PACKET_TRACKER)
		kplora_parser_PACKET_TRACKER(RSSI, buf);

	//Telemetry frame - sensors data
	if((pHeader->packet_id.msg_type) == PACKET_SENSORS)
		kplora_parser_PACKET_SENSORS(RSSI, buf);

	//Telemetry frame - ADCS
	if((pHeader->packet_id.msg_type) == PACKET_ADCS)
		kplora_parser_PACKET_ADCS(RSSI, buf);

	// RECU TeleCommand
	if((pHeader->packet_id.msg_type) == PACKET_RECU_TC)
		ret = kplora_parser_PACKET_RECU_TC(RSSI, buf);

	// RECU TeleCommand
	if((pHeader->packet_id.msg_type) == PACKET_RECU_TM)
		kplora_parser_PACKET_RECU_TM(RSSI, buf);

	// RECU Config
	else if((pHeader->packet_id.msg_type) == PACKET_RECU_CFG)
		kplora_parser_PACKET_RECU_CFG(RSSI, buf);

	return ret;
}

uint8_t kplora_parser_PACKET_RECU_TC(float RSSI, uint8_t * buf){
	//Jeśli jest zawleczka
	if(SM_getMode() == SM_MODE_SAFE){
		return 0;
	}

	kppacket_header_t  * pHeader __attribute__((unused));
	kppacket_recu_tc_t * pPayload;

	pHeader   = (kppacket_header_t*)buf;
	pPayload = (kppacket_recu_tc_t*)(buf + sizeof(kppacket_header_t));

	if(pHeader->packet_id.encoded){
		Encryption_decode((uint8_t*)pPayload, sizeof(kppacket_recu_tc_t));
		pHeader->packet_id.encoded = 0;
	}

	int16_t size = sizeof(kppacket_header_t) + sizeof(kppacket_recu_tc_t);
	volatile uint16_t calc_crc16 = crc16((uint8_t*)pHeader, size-2);

	// Reject packets with invalid CRC
	if(pPayload->CRC16 != calc_crc16)
		return 0;

	SM_setState(pPayload->state_abort, pPayload->state_arm, pPayload->state_trigger);

	return 1;
}

void kplora_parser_PACKET_RECU_CFG(float RSSI, uint8_t * buf){
	kppacket_header_t  * pHeader __attribute__((unused));
	kppacket_recu_cfg_t * pPlayload;

	pHeader   = (kppacket_header_t*)buf;
	pPlayload = (kppacket_recu_cfg_t*)(buf + sizeof(kppacket_header_t));

	//pPlayload->time_to_start_1s;
	//pPlayload->time_ign_to_mov_100ms;

	Servo_setCfg(1, pPlayload->servo1_max, pPlayload->servo1_min);
	Servo_setCfg(2, pPlayload->servo2_max, pPlayload->servo2_min);
	Servo_setCfg(3, pPlayload->servo3_max, pPlayload->servo3_min);
}

kppacket_t kplora_pack_PACKET_RECU_TM(uint32_t timestamp_ms, uint8_t seed, bool encryption) {
	kppacket_t packet;
	kppacket_header_t  * pHeader;
	kppacket_recu_tm_t * pPlayload;

	packet.packet_len = sizeof(kppacket_header_t) + sizeof(kppacket_recu_tm_t);
	pHeader   = (kppacket_header_t*) &packet.header;
	pPlayload = (kppacket_recu_tm_t*)(packet.payload);

	pHeader->packet_id.msg_type 	= PACKET_RECU_TM;
	pHeader->packet_id.msg_ver 		= 0;
	pHeader->packet_id.retransmit 	= 0;
	pHeader->packet_id.encoded 		= 0;
	pHeader->packet_id.redu 		= 0;
	pHeader->sender_id 				= own_short_id;
	pHeader->dest_id 				= 0;
	pHeader->packet_no 				= KPLORA_packetCounter++;
	pHeader->timestamp_ms 			= timestamp_ms;

	pPlayload->seed					= seed;
	pPlayload->Vbat_1000			= (uint16_t)(Analog_getVbat()*1000.0f);

	pPlayload->state_mode			= SM_getMode();
	pPlayload->state_arm			= SM_getArmState();
	pPlayload->state_trigger		= SM_getTriggerState();
	pPlayload->state_abort			= SM_getAbortState();

	pPlayload->ign1_state 			= IGN_getState(1);
	pPlayload->ign1_cont 			= IGN1_check();
	pPlayload->ign2_state 			= IGN_getState(2);
	pPlayload->ign2_cont 			= IGN2_check();
	pPlayload->servo1_pwr  			= 0;		// TODO sprawdzanie właczenia serw
	pPlayload->servo23_pwr 			= 0;

	pPlayload->servo1 				= (int8_t)Servo_getPercentage(1);
	pPlayload->servo2 				= (int8_t)Servo_getPercentage(2);
	pPlayload->servo3 				= (int8_t)Servo_getPercentage(3);

	pPlayload->CRC16 				= crc16((uint8_t*)pHeader, packet.packet_len-2);

	if(encryption == true){
		packet.header.packet_id.encoded = 1;
		Encryption_encode((uint8_t*)packet.payload, sizeof(kppacket_recu_tm_t));
	}

	return packet;
}
