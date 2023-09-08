/*
 * TeleCommand.h
 *
 *  Created on: 4 sie 2021
 *      Author: bartek
 */

#ifndef TELECOMMAND_H_
#define TELECOMMAND_H_

typedef union{
  uint8_t buf[3];
  struct{
    uint8_t ID;
    uint8_t arm_state     :1;
    uint8_t ign_state     :1;
    uint8_t mov_state     :1;
    uint8_t abort_state   :1;
    uint8_t               :0;

    uint8_t CRC;
  };
} tc_CMDMINI_t;

typedef struct{
	uint8_t ID;

	uint8_t mode			:1;
	uint8_t arm_state		:1;
	uint8_t counter_state	:1;
	uint8_t abort_state		:1;
	uint8_t log_state		:1;
	uint8_t 				:0;

	uint8_t IGN1_state		:1;
	uint8_t IGN2_state		:1;
	uint8_t servo1_state	:1;
	uint8_t servo2_state	:1;
	uint8_t servo3_state	:1;
	uint8_t 				:0;

	uint8_t CRC;
} tc_CMDFS_t;

typedef struct{
	uint8_t ID;

	uint8_t IGN1_state		:1;
	uint8_t IGN2_state		:1;
	uint8_t servo1_pwr		:1;
	uint8_t servo23_pwr		:1;
	uint8_t					:0;

	uint8_t servo1;
	uint8_t servo2;
	uint8_t servo3;

	uint8_t CRC;
} tc_CMDMC_t;

typedef struct{
	uint8_t ID;

	uint8_t time_to_start_1s;
	uint8_t time_ign_to_mov_100ms;
	uint8_t servo1_min;
	uint8_t servo1_max;
	uint8_t servo2_min;
	uint8_t servo2_max;
	uint8_t servo3_min;
	uint8_t servo3_max;

	uint8_t CRC;
} tc_CFG_t;

void TC_parser(uint8_t * buf, uint8_t len);

#endif /* TELECOMMAND_H_ */
