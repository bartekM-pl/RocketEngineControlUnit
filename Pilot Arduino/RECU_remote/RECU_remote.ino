// include the library
#include "utils.h"
#include <RadioLib.h>

#define TC_CS_SEED 0x12

#define LED_GREEN 5
#define LED_RED 20
#define LED_YELLOW 6
#define LED_BLUE 9

#define SWITCH_ABORT 12
#define SWITCH_ARM 11
#define SWITCH_IGNITION 10

#define RADIO_SCLK_PIN              15
#define RADIO_MISO_PIN              14
#define RADIO_MOSI_PIN              16
#define RADIO_CS_PIN                8
#define RADIO_DI0_PIN               7
#define RADIO_RST_PIN               4
#define RADIO_DI1_PIN               3
SX1276 radio = new Module(RADIO_CS_PIN, RADIO_DI0_PIN, RADIO_RST_PIN, RADIO_DI1_PIN);

uint32_t LED_LoopBlinker = 0;

uint32_t LED_LinkBlinker = 0;
uint8_t  LED_LinkState = 0;
uint8_t  LED_RedState = 0;
uint8_t  LED_GreenState = 0;

uint8_t SW_CHANGE = 0;
uint8_t SW_ARM = 0;
uint8_t SW_IGN = 0;
uint8_t SW_ABORT = 0;

void LED_srv(){
  if (millis() - LED_LoopBlinker >= 300) {
    LED_LoopBlinker = millis();
    digitalWrite(LED_YELLOW, !digitalRead(LED_YELLOW));
  }

//------------ BLUE LED handler -------------------
  if(LED_LinkState){
    LED_LinkState = 0;
    LED_LinkBlinker = millis();
    digitalWrite(LED_BLUE, 0);
  } else {
    if(millis() - LED_LinkBlinker >= 50)
      digitalWrite(LED_BLUE, 1);
  }

//------------ RED LED handler -------------------
  if(LED_RedState){
    LED_RedState = 0;
    digitalWrite(LED_RED, 0);
  }
  else{
    digitalWrite(LED_RED, 1);
  }

//------------ GREEN LED handler -------------------
  if(LED_GreenState){
    LED_GreenState = 0;
    digitalWrite(LED_GREEN, 0);
  }
  else{
    digitalWrite(LED_GREEN, 1);
  }
}

void Switch_srv(){
  if(digitalRead(SWITCH_ARM) == HIGH){
    if(SW_ARM == 0) SW_CHANGE = 1;
    SW_ARM = 1;
  }
  else{
    if(SW_ARM == 1) SW_CHANGE = 1;
    SW_ARM = 0;
  }

  if(SW_ARM == 0)
    return;
    
  if(digitalRead(SWITCH_ABORT) == LOW){
    if(SW_ABORT == 0) SW_CHANGE = 1;
    SW_ABORT = 1;
  }
  //else
  //  SW_ABORT = 0;

  if(digitalRead(SWITCH_IGNITION) == LOW){
    if(SW_IGN == 0) SW_CHANGE = 1;
    SW_IGN = 1;
  }
  //else
  //  SW_IGN = 0;

  
}

void LORA_init(){
  // initialize SX1278 with default settings
  Serial.print(F("[SX1278] Initializing ... "));
  int state = radio.begin();
  if (state == ERR_NONE) {
    Serial.println(F("success!"));
  } else {
    Serial.print(F("failed, code "));
    Serial.println(state);
    while (true);
  }

  radio.setFrequency(868.0);
  radio.setBandwidth(125);        // 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125, 250, 500
  radio.setSpreadingFactor(8);   // 6 - 12
  radio.setCodingRate(5);
  radio.setSyncWord(0x14);        // set LoRa sync word to 0x14
  radio.setOutputPower(5);       // set output power to 10 dBm (accepted range is -3 - 17 dBm)
  radio.setPreambleLength(5);    // set LoRa preamble length to 15 symbols (accepted range is 6 - 65535)
  radio.setGain(0);               // set amplifier gain to 1 (accepted range is 1 - 6, where 1 is maximum gain), 0=AGC
  radio.setCRC(true);
}

int8_t TC_frameCheck(uint8_t * buf, uint8_t len){
  uint8_t res = TC_CS_SEED;
  for(uint8_t i=0; i<len; i++){
    res ^= *(buf++);
  }

  return res;
}

tc_CMDMINI_t TC_generateFrame(uint8_t arm, uint8_t ign, uint8_t abrt){
  tc_CMDMINI_t tc_CMDMINI_d = {.buf = {0,0,0}};
  tc_CMDMINI_d.ID = 0xAA;
  
  tc_CMDMINI_d.arm_state   = (arm == 1);
  tc_CMDMINI_d.ign_state   = (ign == 1);
  tc_CMDMINI_d.abort_state = (abrt == 1);
  tc_CMDMINI_d.CRC = TC_frameCheck(tc_CMDMINI_d.buf, 2);

  return tc_CMDMINI_d;
}

void LORA_srv(){
  static long LORA_loopTimer = millis();
   if ((millis() - LORA_loopTimer >= 300) || SW_CHANGE) {
    LORA_loopTimer = millis();
    SW_CHANGE = 0;
    LED_LinkState = 1;
    tc_CMDMINI_t tc_CMDMINI_d = TC_generateFrame(SW_ARM, SW_IGN, SW_ABORT);
    radio.transmit((uint8_t*)(&tc_CMDMINI_d), sizeof(tc_CMDMINI_t));
    //radio.transmit("TST");

    for(uint16_t i=0;i<sizeof(tc_CMDMINI_t);i++){
      //uint8_t tmp = *(uint8_t*)((&tc_CMDMINI_d)+i);
      Serial.print("0x");
      Serial.print(tc_CMDMINI_d.buf[i], HEX);
      Serial.print(" ");
    }
    Serial.print("\n");
  }
}

void setup() {
  Serial.begin(115200);
  //while (!Serial);

  LORA_init();
  
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_BLUE, OUTPUT);

  pinMode(SWITCH_IGNITION, INPUT);
  digitalWrite(SWITCH_IGNITION, HIGH);

  pinMode(SWITCH_ARM, INPUT);

  pinMode(SWITCH_ABORT, INPUT);
  digitalWrite(SWITCH_ABORT, HIGH);

  delay(1000);
  digitalWrite(LED_GREEN, 1);
  digitalWrite(LED_RED, 1);
  digitalWrite(LED_YELLOW, 1);
  digitalWrite(LED_BLUE, 1);

  LED_LoopBlinker = millis();
}

void loop() {
  if(SW_ABORT){
  }

  if(!SW_ARM)
    LED_RedState = 1;
  else
    LED_GreenState = 1;


  Switch_srv();
  LORA_srv();
  LED_srv();
  
  
//  if(digitalRead(SWITCH_X) == HIGH)
//    digitalWrite(LED_YELLOW, 0);
//  else
//    digitalWrite(LED_YELLOW, 1);

  
  //delay(50);
}
