// include the library
#include <Arduino.h>

#include "BOARD.h"
#include "esp_log.h"
#include "PWR_driver.h"
#include "LED_driver.h"
#include "VBAT_driver.h"
#include "SW_driver.h"
#include "OLED_driver.h"
#include "SEQ_driver.h"
#include "LORA_driver.h"

void setup() {
  // Initial delay to deal with PWR switch bounce
  delay(3000);

  Serial.begin();

  // Init PWR driver
  PWR_init(SWITCH_PWR_PIN);

  // PWR Switch not pressed -> go to sleep
  if(!PWR_getState()){
    pinMode(VEXT_EN_PIN, INPUT);
    pinMode(VBAT_MEAS_EN, INPUT);
    PWR_sleep(SWITCH_PWR_PIN);
  }

  LED_init(LED_GREEN_PIN, LED_BLUE_PIN, LED_BOARD_PIN);
  VBAT_init(VBAT_PIN, VBAT_MEAS_EN);
  SW_init(SWITCH_ARM_PIN, SWITCH_IGN_PIN, SWITCH_FUN_PIN);

  // Enable Ext. Per.
  pinMode(VEXT_EN_PIN,   OUTPUT);
  digitalWrite(VEXT_EN_PIN, LOW);
  delay(100);

  OLED_init();

  Serial.println("Lora init start");

  LORA_setTargetID(0xB15ECDE0);
  LORA_init(RADIO_CS_PIN, RADIO_DI1_PIN, RADIO_RST_PIN, RADIO_BUSY_PIN);
  Serial.println("Lora init done");
  
  SEQ_init();
  Serial.println("SEQ init done");
  delay(1000);

  Serial.println("Start loop");
}

void loop() {
  PWR_srv();
  LED_srv();
  SW_srv();
  SEQ_srv(SW_getARM(), SW_getIGN());
  LORA_setSwitchState(SEQ_getArmingState(), SEQ_getLaunchState(), 0);
  LORA_srv(SEQ_getChange());

  LED_set(LED_GREEN, SEQ_getLaunchState());

  OLED_setIgnStatus(LORA_getRecuState_ign1_cont());
  OLED_setTargetIdStatus(LORA_getTargetID());
  OLED_setRadioStatus(LORA_getLastRSSI(), millis(), LORA_getPacketRate());  // get RSSI from LORA driver
  OLED_setBatteryStatus(VBAT_get(), LORA_getRecuState_vbat());
  OLED_setSeqState(SEQ_getStateString());
  OLED_srv();
  
  SW_getFUN_short();
  SW_getFUN_long();

}
