/*
 * TeleMetry.h
 *
 *  Created on: 10 sie 2021
 *      Author: b.moczala
 */

#ifndef TELEMETRY_H_
#define TELEMETRY_H_

typedef struct{
  uint8_t ID;
  uint8_t Vbat_10;

  uint8_t mode        :1;
  uint8_t arm_state   :1;
  uint8_t ign_state   :1;
  uint8_t mov_state   :1;
  uint8_t abort_state :1;
  uint8_t log_state   :1;
  uint8_t             :0;

  uint8_t ign1_state  :1;
  uint8_t ign1_cont   :1;
  uint8_t ign2_state  :1;
  uint8_t ign2_cont   :1;
  uint8_t servo1_pwr  :1;
  uint8_t servo23_pwr :1;
  uint8_t             :0;

  int8_t servo1;
  int8_t servo2;
  int8_t servo3;
  uint8_t crc;
} TM_hearbeat_t;

void TM_HeartBeat(uint8_t * buffer_out);

#endif /* TELEMETRY_H_ */
