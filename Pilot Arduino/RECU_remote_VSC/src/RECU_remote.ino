// include the library
#include <Arduino.h>
#include <RadioLib.h>

#include "esp_log.h"
#include "utils.h"
#include "PWR_driver.h"
#include "LED_driver.h"
#include "VBAT_driver.h"
#include "SW_driver.h"
#include "OLED_driver.h"



#define TC_CS_SEED 0x12

#define SWITCH_ARM_PIN 16
#define SWITCH_IGN_PIN 15
#define SWITCH_FUN_PIN  6
#define SWITCH_PWR_PIN 18
#define VBAT_MEAS_EN   SWITCH_PWR_PIN

#define LED_GREEN_PIN   34
#define LED_BLUE_PIN    33
#define LED_BOARD_PIN   35

#define VEXT_EN_PIN 36
#define I2C_SDA_PIN  4
#define I2C_SCL_PIN  5

#define VBAT_PIN 1

#define RADIO_SCLK_PIN              9
#define RADIO_MISO_PIN              11
#define RADIO_MOSI_PIN              10
#define RADIO_CS_PIN                8
#define RADIO_BUSY_PIN              13
#define RADIO_RST_PIN               12
#define RADIO_DI1_PIN               14
SX1262 radio = new Module(RADIO_CS_PIN, RADIO_DI1_PIN, RADIO_RST_PIN, RADIO_BUSY_PIN);

uint8_t SW_CHANGE  = 0;
uint8_t SW_ARM_cnt = 0;
uint8_t SW_IGN_cnt = 0;
uint8_t SW_MOV_cnt = 0;
uint8_t SW_FUN_cnt = 0;

RF_stateMachine_t RF_stateMachine_d = RF_IDLE;
TM_hearbeat_t TM_hearbeat_d;




void Switch_srv(){
  if(digitalRead(SWITCH_ARM_PIN) == HIGH){
    if(SW_ARM_cnt == 0) SW_CHANGE = 1;
    SW_ARM_cnt = 1;
  }
  else{
    if(SW_ARM_cnt == 1) SW_CHANGE = 1;
    SW_IGN_cnt = 0;
    SW_ARM_cnt = 0;
  }
    
  // if((digitalRead(SWITCH_ABORT_PIN) == LOW) && (digitalRead(SWITCH_ARM_PIN) == LOW)){
  //   if(SW_ABORT_cnt == 0) SW_CHANGE = 1;
  //   SW_ABORT = 1;
  // }

  // if((digitalRead(SWITCH_ABORT_PIN) == LOW) && (digitalRead(SWITCH_ARM_PIN) == HIGH)){
  //   if(SW_MOV_cnt == 0) SW_CHANGE = 1;
  //   SW_MOV_cnt = 1;
  // }
      
  // if((digitalRead(SWITCH_IGNITION_PIN) == LOW) && (digitalRead(SWITCH_ARM_PIN) == HIGH)){
  //   if(SW_IGN_cnt == 0) SW_CHANGE = 1;
  //   SW_IGN_cnt = 1;
  // }
}

void LORA_init(){
  // initialize SX1278 with default settings
  Serial.print(F("[SX1278] Initializing ... "));
  int state = radio.begin();
  if (state == RADIOLIB_ERR_NONE) {
    Serial.println(F("success!"));
  } else {
    Serial.print(F("failed, code "));
    Serial.println(state);
    while (true);
  }

  radio.setFrequency(868.03);
  radio.setBandwidth(125);        // 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125, 250, 500
  radio.setSpreadingFactor(8);   // 6 - 12
  radio.setCodingRate(5);
  radio.setSyncWord(0x14);        // set LoRa sync word to 0x14
  radio.setOutputPower(5);       // set output power to 10 dBm (accepted range is -3 - 17 dBm)
  radio.setPreambleLength(5);    // set LoRa preamble length to 15 symbols (accepted range is 6 - 65535)
  radio.setCRC(true);
}

int8_t TC_frameCRC(uint8_t * buf, uint8_t len){
  uint8_t res = TC_CS_SEED;
  for(uint8_t i=0; i<len; i++){
    res ^= *(buf++);
  }

  return res;
}

tc_CMDMINI_t TC_generateFrame(uint8_t arm, uint8_t ign, uint8_t mov, uint8_t abrt){
  tc_CMDMINI_t tc_CMDMINI_d = {.buf = {0,0,0}};
  tc_CMDMINI_d.ID = 0xAA;
  
  tc_CMDMINI_d.arm_state   = (arm == 1);
  tc_CMDMINI_d.ign_state   = (ign == 1);
  tc_CMDMINI_d.mov_state   = (mov == 1);
  tc_CMDMINI_d.abort_state = (abrt == 1);
  tc_CMDMINI_d.CRC = TC_frameCRC(tc_CMDMINI_d.buf, 2);

  Serial.print("Arm:");
  Serial.print(arm);
  Serial.print(" Ign:");
  Serial.print(ign);
  Serial.print(" MOV:");
  Serial.print(mov);
  Serial.print(" ABORT:");
  Serial.println(abrt);

  return tc_CMDMINI_d;
}

void LORA_srv(){
  static long LORA_loopTimer = millis();
   if ((millis() - LORA_loopTimer >= 300) || SW_CHANGE) {
    LORA_loopTimer = millis();
    SW_CHANGE = 0;
    RF_stateMachine_d = RF_TX_START;
   }
   
   tc_CMDMINI_t tc_CMDMINI_d;
   static long time_buffer = 0;
   
   switch(RF_stateMachine_d){
    case RF_IDLE:
      break;
      
    case RF_TX_START:
      //Serial.print(F("RF_TX_START  "));
      //Serial.println(millis());
      tc_CMDMINI_d = TC_generateFrame((SW_ARM_cnt!=0), (SW_IGN_cnt!=0), (SW_MOV_cnt!=0), 0 /*(SW_ABORT_cnt!=0)*/);
      radio.startTransmit((uint8_t*)(&tc_CMDMINI_d), sizeof(tc_CMDMINI_t), 0);
      time_buffer = millis();
      RF_stateMachine_d = RF_TX_IN_PROGRESS;
      break;
      
    case RF_TX_IN_PROGRESS:
      //Serial.println(F("RF_TX_IN_PROGRESS"));
      if(digitalRead(RADIO_DI1_PIN)){ //lub DIO1 - sprawdzić
        RF_stateMachine_d = RF_START_RX;
      }
      if((time_buffer+500) <= millis()){  //timeout
        Serial.println(F("TX timeout"));
        RF_stateMachine_d = RF_START_RX;
      }
      break;
      
    case RF_START_RX:
      //Serial.println(F("RF_START_RX"));
      radio.startReceive(sizeof(TM_hearbeat_t), RADIOLIB_SX127X_RXSINGLE); //lub SX127X_RXCONTINUOUS
      time_buffer = millis();
      RF_stateMachine_d = RF_RX_IN_PROGRESS;
      break;
      
    case RF_RX_IN_PROGRESS:
      //Serial.println(F("RF_RX_IN_PROGRESS"));
      if(digitalRead(RADIO_DI1_PIN)){ //lub DIO1 - sprawdzić
        RF_stateMachine_d = RF_RX_DONE;
      }
      if((time_buffer+1000) <= millis()){  //timeout
        RF_stateMachine_d = RF_RX_TIMEOUT;
      }
      break;
      
    case RF_RX_TIMEOUT:
      Serial.println(F("RF_RX_TIMEOUT"));
      RF_stateMachine_d = RF_IDLE;
      break;
      
    case RF_RX_DONE:
      //Serial.println(F("RF_RX_DONE"));
      //dekodowanie odebranych danych
      if(radio.readData((uint8_t*)(&TM_hearbeat_d), sizeof(TM_hearbeat_t)) == RADIOLIB_ERR_NONE){
        LED_set(LED_BLUE, 1);
        if(TM_hearbeat_d.ign2_cont){
          LED_set(LED_GREEN, 1);
          //LED_RedState = 0;
        } else {
          LED_set(LED_GREEN, 0);
          //LED_RedState = 1;
        }
        /*
        //wypisz odebrane dane
        // print RSSI (Received Signal Strength Indicator)
        Serial.print(F("[SX1278] RSSI:\t\t"));
        Serial.print(radio.getRSSI());
        Serial.println(F(" dBm"));

        // print SNR (Signal-to-Noise Ratio)
        Serial.print(F("[SX1278] SNR:\t\t"));
        Serial.print(radio.getSNR());
        Serial.println(F(" dB"));

        // print frequency error
        Serial.print(F("[SX1278] Frequency error:\t"));
        Serial.print(radio.getFrequencyError());
        Serial.println(F(" Hz"));
        
        Serial.print(F("[RECU] ARM: "));
        Serial.print(TM_hearbeat_d.arm_state);
        Serial.print(F("\t"));
        Serial.print(F("IGN: "));
        Serial.print(TM_hearbeat_d.ign_state);
        Serial.print(F("\t"));
        Serial.print(F("MOV: "));
        Serial.print(TM_hearbeat_d.mov_state);
        Serial.print(F("\t"));
        Serial.print(F("ABORT: "));
        Serial.println(TM_hearbeat_d.abort_state);
        
        Serial.print(F("[RECU] Vbat:\t"));
        Serial.print(TM_hearbeat_d.Vbat_10/10.0f);
        Serial.println(F(" V"));
        
        Serial.print(F("[RECU] IGN1 state:\t"));
        Serial.print(TM_hearbeat_d.ign1_state);
        Serial.print(F(". Cont: "));
        Serial.println(TM_hearbeat_d.ign1_cont);
        
        Serial.print(F("[RECU] IGN2 state:\t"));
        Serial.print(TM_hearbeat_d.ign2_state);
        Serial.print(F(". Cont: "));
        Serial.println(TM_hearbeat_d.ign2_cont);
        
        Serial.print(F("[RECU] Servos:\t"));
        Serial.print(TM_hearbeat_d.servo1);
        Serial.print(F(", "));
        Serial.print(TM_hearbeat_d.servo2);
        Serial.print(F(", "));
        Serial.println(TM_hearbeat_d.servo3);
        */
      }
      RF_stateMachine_d = RF_IDLE;
      break;
    default:
      Serial.println(F("default"));
      break;
   }
}

void setup() {
  // Initial delay to deal with PWR switch bounce
  delay(1000);

  // Init PWR driver
  PWR_init(SWITCH_PWR_PIN);

  // PWR Switch not pressed -> go to sleep
  if(!PWR_getState()){
    pinMode(VEXT_EN_PIN, INPUT);
    PWR_sleep(SWITCH_PWR_PIN);
  }

  LED_init(LED_GREEN_PIN, LED_BLUE_PIN, LED_BOARD_PIN);
  VBAT_init(VBAT_PIN);
  SW_init(SWITCH_ARM_PIN, SWITCH_IGN_PIN, SWITCH_FUN_PIN);

  pinMode(VEXT_EN_PIN,   OUTPUT);
  digitalWrite(VEXT_EN_PIN, LOW);
  delay(100);


  OLED_init();

  Serial.begin(115200);
  //while (!Serial);

  Serial.println("Lora init start");

  //LORA_init();
  Serial.println("Lora init done");
  
  
  

  delay(1000);
  

  
}

void loop() {
  PWR_srv();
  LED_srv();
  SW_srv();
  //LORA_srv();
  

  // Execute every 100ms
  static long srv_timer = millis();
  if (millis() - srv_timer >= 1000) {
    srv_timer = millis();

    if(SW_getIGN())
      LED_set(LED_BLUE, 1);
    else
      LED_set(LED_BLUE, 0);

    if(SW_getARM())
      LED_set(LED_GREEN, 1);
    else
      LED_set(LED_GREEN, 0);

  }
  else{
      return;
  }
  

}
