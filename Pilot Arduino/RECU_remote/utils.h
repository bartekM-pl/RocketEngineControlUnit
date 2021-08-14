#ifndef UTILS_H
#define UTILS_H

typedef union{
  uint8_t buf[3];
  struct{
    uint8_t ID;
    uint8_t arm_state     :1;
    uint8_t ign_state     :1;
    uint8_t abort_state   :1;
    uint8_t               :0;
  
    uint8_t CRC;
  };
} tc_CMDMINI_t;

typedef struct{
  uint8_t ID;
  uint8_t Vbat_10;

  uint8_t arm_state   :1;
  uint8_t ign_state   :1;
  uint8_t abort_state :1;
  uint8_t             :0;

  uint8_t ign1_state : 1;
  uint8_t ign1_cont  : 1;
  uint8_t ign2_state : 1;
  uint8_t ign2_cont  : 1;
  uint8_t servo_pwr  : 1;
  uint8_t : 0;

  int8_t servo1;
  int8_t servo2;
  int8_t servo3;
  uint8_t crc;
} TM_hearbeat_t;

#endif /* UTILS_H */

/*** end of file ***/
