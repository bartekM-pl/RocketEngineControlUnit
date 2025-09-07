/*
 * kplora.h
 *
 *  Created on: 4 sie 2021
 *      Author: bartek
 */

#ifndef KPLORA_H_
#define KPLORA_H_

#include "kplora_packets_def.h"

void 		kplora_setOwnId(uint32_t id);
uint8_t		kplora_packet_parser(uint8_t * buf, uint8_t len, float RSSI);
kppacket_t 	kplora_pack_PACKET_RECU_TM(uint32_t timestamp_ms, uint8_t seed, bool encryption);

#endif /* KPLORA_H_ */
