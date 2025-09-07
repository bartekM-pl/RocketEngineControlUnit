#pragma once

typedef enum{
  RF_IDLE,
  RF_START_RX,
  RF_RX_IN_PROGRESS,
  RF_RX_TIMEOUT,
  RF_RX_DONE,
  RF_TX_START,
  RF_TX_IN_PROGRESS
} RF_stateMachine_t;

void LORA_RST();
void LORA_SLEEP();
void LORA_exitSleep();
void LORA_init(uint8_t cs_pin, uint8_t dio1_pin, uint8_t rst_pin, uint8_t busy_pin);
void LORA_setTargetID(uint32_t val);
uint32_t LORA_getTargetID();
void LORA_setSwitchState(bool sw_arm, bool sw_ign, bool sw_mov, bool abort);
float LORA_getLastRSSI();
float LORA_getPacketRate();
float LORA_getRecuState_vbat();
bool LORA_getRecuState_ign1_cont();
void LORA_srv(bool new_cmd);