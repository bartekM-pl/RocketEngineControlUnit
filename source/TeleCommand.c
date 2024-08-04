/*
 * TeleCommand.c
 *
 *  Created on: 4 sie 2021
 *      Author: bartek
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "servo.h"
#include "igniter.h"
#include "StateMachine.h"
#include "kplora_packets_def.h"
#include "TeleCommand.h"

void kplora_parser_PACKET_RECU_TC		(float RSSI, uint8_t * buf);
void kplora_parser_PACKET_RECU_TM		(float RSSI, uint8_t * buf);
void kplora_parser_PACKET_RECU_CFG		(float RSSI, uint8_t * buf);

#define WEAK __attribute__ ((weak))
WEAK void kplora_parser_PACKET_LEGACY_FULL	(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_TRACKER		(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_SENSORS		(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_ADCS			(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_RECU_TC		(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_RECU_TM		(float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_RECU_CFG		(float RSSI, uint8_t * buf);


void kplora_packet_parser(uint8_t * buf, uint8_t len, float RSSI){
	//Telemetry frame - full state
	if((*buf) == PACKET_LEGACY_FULL)
		kplora_parser_PACKET_LEGACY_FULL(RSSI, buf);

	//Tracker frame - full state retransmitted
	if((*buf) == PACKET_TRACKER)
		kplora_parser_PACKET_TRACKER(RSSI, buf);

	//Telemetry frame - sensors data
	if((*buf) == PACKET_SENSORS)
		kplora_parser_PACKET_SENSORS(RSSI, buf);

	//Telemetry frame - ADCS
	if((*buf) == PACKET_ADCS)
		kplora_parser_PACKET_ADCS(RSSI, buf);

	// RECU TeleCommand
	if((*buf) == PACKET_RECU_TC)
		kplora_parser_PACKET_RECU_TC(RSSI, buf);

	// RECU TeleCommand
	if((*buf) == PACKET_RECU_TM)
		kplora_parser_PACKET_RECU_TM(RSSI, buf);

	// RECU Config
	else if((*buf) == PACKET_RECU_CFG)
		kplora_parser_PACKET_RECU_CFG(RSSI, buf);
}

void kplora_parser_PACKET_RECU_TC(float RSSI, uint8_t * buf){
	//Jeśli jest zawleczka
	if(SM_getMode() == SM_MODE_SAFE){
		return;
	}

	kppacket_header_t  * pHeader __attribute__((unused));
	kppacket_recu_tc_t * pPlayload;

	pHeader   = (kppacket_header_t*)buf;
	pPlayload = (kppacket_recu_tc_t*)(buf + sizeof(kppacket_header_t));

	// Check ABORT state
	if(pPlayload->state_abort){
		Servo_MOV_close();
		IGN_set(2, 0);
		//IGN_set(1, 0);
		SM_setIgnState(0);
		SM_setMovState(0);
		SM_setAbortState(1);
	}
	// No ABORT - proceed further
	else {
		if(pPlayload->state_arm){
			SM_setArmState(1);
			SM_setIgnState((pPlayload->state_trigger));
			SM_setMovState(pPlayload->state_trigger);

			Servo_MOV_set(pPlayload->state_trigger);
			IGN_set(2, (pPlayload->state_trigger));
		} else {
			IGN_set(2, 0);
			SM_setIgnState(0);
			SM_setArmState(0);
		}
	}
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

