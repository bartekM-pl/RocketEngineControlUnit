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
  delay(1000);

    //Serial.begin();
  Serial.begin();

  // Init PWR driver
  PWR_init(SWITCH_PWR_PIN);

  LED_init(LED_GREEN_PIN, LED_BLUE_PIN, LED_BOARD_PIN);
  VBAT_init(VBAT_PIN, VBAT_MEAS_EN);
  SW_init(SWITCH_ARM_PIN, SWITCH_IGN_PIN, SWITCH_FUN_PIN);

  // Enable Ext. Per.
  pinMode(VEXT_EN_PIN,   OUTPUT);
  digitalWrite(VEXT_EN_PIN, LOW);
  delay(100);

  OLED_init();

  Serial.println("Lora init start");

  // Target ID set
  // TODO make target ID selection like a PRO - array of structers containing ID+Name+Freq
  LORA_setTargetID(0xB15ECDE0); // Spare board
  //LORA_setTargetID(0x1862b8db);
  //LORA_setTargetID(0x66ee4c94);


  esp_reset_reason_t reason = esp_reset_reason();
  Serial.print("Reset Reason was: "); Serial.println(esp_reset_reason());
  Serial.print("Reset Reason2 was: "); Serial.println(reason);
  if(reason == 8){
    Serial.println("meh");
  } 
  

  LORA_init(RADIO_CS_PIN, RADIO_DI1_PIN, RADIO_RST_PIN, RADIO_BUSY_PIN);

  SEQ_init();
  Serial.println("SEQ init done");
  delay(1000);

  Serial.println("Start loop");
}

void loop() {
  //PWR_srv();
  LED_srv();
  SW_srv();
  SEQ_srv(SW_getARM(), SW_getIGN(), SW_getABORT());
  LORA_setSwitchState(SEQ_getArmingState(), SEQ_getLaunchState(), 0, SEQ_getAbortState());
  LORA_srv(SEQ_getChange());

  LED_set(LED_GREEN, SEQ_getLaunchState());

  OLED_setIgnStatus(LORA_getRecuState_ign1_cont());
  OLED_setTargetIdStatus(LORA_getTargetID());
  OLED_setRadioStatus(LORA_getLastRSSI(), millis(), LORA_getPacketRate());  // get RSSI from LORA driver
  OLED_setBatteryStatus(VBAT_get(), LORA_getRecuState_vbat());
  OLED_setSeqState(SEQ_getStateString());
  OLED_srv();
  
  // Target ID selection
  // SW_getFUN_short();
  // if(SW_getFUN_long()){
  //   if(LORA_getTargetID() == 0x66ee4c94){
  //     SEQ_reset();
  //     LORA_setTargetID(0x1862b8db);
  //   }

  //   else{
  //     SEQ_reset();
  //     LORA_setTargetID(0x66ee4c94);
  //   }
  // }
}
