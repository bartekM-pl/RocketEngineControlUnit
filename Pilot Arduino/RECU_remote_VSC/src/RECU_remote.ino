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

#define VBAT_PIN 9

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
uint8_t SW_MOV = 0;
uint8_t SW_ABORT = 0;

RF_stateMachine_t RF_stateMachine_d = RF_IDLE;
TM_hearbeat_t TM_hearbeat_d;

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
    //LED_RedState = 0;
    digitalWrite(LED_RED, 0);
  }
  else{
    digitalWrite(LED_RED, 1);
  }

//------------ GREEN LED handler -------------------
  if(LED_GreenState){
    //LED_GreenState = 0;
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
    SW_IGN = 0;
    SW_ARM = 0;
  }
    
  if((digitalRead(SWITCH_ABORT) == LOW) && (digitalRead(SWITCH_ARM) == LOW)){
    if(SW_ABORT == 0) SW_CHANGE = 1;
    SW_ABORT = 1;
  }

  if((digitalRead(SWITCH_ABORT) == LOW) && (digitalRead(SWITCH_ARM) == HIGH)){
    if(SW_MOV == 0) SW_CHANGE = 1;
    SW_MOV = 1;
  }
      
  if((digitalRead(SWITCH_IGNITION) == LOW) && (digitalRead(SWITCH_ARM) == HIGH)){
    if(SW_IGN == 0) SW_CHANGE = 1;
    SW_IGN = 1;
  }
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
  radio.setGain(0);               // set amplifier gain to 1 (accepted range is 1 - 6, where 1 is maximum gain), 0=AGC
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
      tc_CMDMINI_d = TC_generateFrame(SW_ARM, SW_IGN, SW_MOV, SW_ABORT);
      radio.startTransmit((uint8_t*)(&tc_CMDMINI_d), sizeof(tc_CMDMINI_t), 0);
      time_buffer = millis();
      RF_stateMachine_d = RF_TX_IN_PROGRESS;
      break;
      
    case RF_TX_IN_PROGRESS:
      //Serial.println(F("RF_TX_IN_PROGRESS"));
      if(digitalRead(RADIO_DI0_PIN)){ //lub DIO1 - sprawdzić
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
      if(digitalRead(RADIO_DI0_PIN)){ //lub DIO1 - sprawdzić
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
        LED_LinkState = 1;
        if(TM_hearbeat_d.ign2_cont){
          LED_GreenState = 1;
          LED_RedState = 0;
        } else {
          LED_GreenState = 0;
          LED_RedState = 1;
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
    //LED_ALL_FLASHING = 1;
  }

//  if(!SW_ARM)
//    LED_RedState = 1;
//  else
//    LED_GreenState = 1;


  Switch_srv();
  LORA_srv();
  LED_srv();
  
  
//  if(digitalRead(SWITCH_X) == HIGH)
//    digitalWrite(LED_YELLOW, 0);
//  else
//    digitalWrite(LED_YELLOW, 1);

  
  //delay(50);
}
