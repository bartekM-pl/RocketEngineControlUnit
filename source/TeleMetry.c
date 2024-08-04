/*
 * TeleMetry.c
 *
 *  Created on: 10 sie 2021
 *      Author: b.moczala
 */

#include <stdio.h>
#include <stdlib.h>
#include "MKL27Z4.h"
#include "servo.h"
#include "igniter.h"
#include "analog.h"
#include "StateMachine.h"
#include "kplora_packets_def.h"
#include "TeleMetry.h"

uint16_t KPLORA_packetCounter = 0;

void KPLORA_pack_PACKET_RECU_TM(uint8_t * buffer_out) {
	kppacket_header_t  * pHeader;
	kppacket_recu_tm_t * pPlayload;

	pHeader   = (kppacket_header_t*)  buffer_out;
	pPlayload = (kppacket_recu_tm_t*)(buffer_out + sizeof(kppacket_header_t));

	pHeader->packet_id.msg_type 	= PACKET_RECU_TM;
	pHeader->packet_id.msg_ver 		= 0;
	pHeader->packet_id.retransmit 	= 0;
	pHeader->packet_id.encoded 		= 0;
	pHeader->packet_id.redu 		= 0;
	pHeader->sender_id 				= KPLORA_SENDER_ID;
	pHeader->dest_id 				= 0;
	pHeader->packet_no 				= KPLORA_packetCounter++;
	pHeader->timestamp_ms 			= 0;	//TODO dodać timestamp

	pPlayload->RSSI_downlink		= -127;		//TODO dopisać obsługę RSSI
	pPlayload->seed					= 0;		//TODO dopisać random seed
	pPlayload->Vbat_1000			= (uint16_t)(Analog_getVbat()*1000.0f);

	pPlayload->state_mode			= SM_getMode();
	pPlayload->state_arm			= SM_getArmState();
	pPlayload->state_trigger		= 0;		//TODO dopisać SM_getMovState()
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

	pPlayload->CRC16 				= 0;	//TODO dodać CRC16
}
