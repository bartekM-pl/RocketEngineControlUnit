 // include the library
#include "utils.h"
#include "kplora_packets_def.h"
#include "crc.h"
#include "encode.h"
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

void Encryption_init(uint64_t key);
void Encryption_encode(uint8_t *v, int size);
void Encryption_decode(uint8_t *v, int size);
void     kplora_setOwnId(uint32_t id);
uint8_t   kplora_packet_parser(uint8_t * buf, uint8_t len, float RSSI);
static kppacket_t TC_generateFrame(bool encryption, uint8_t arm, uint8_t trigger, uint8_t abort);

static uint32_t target_id = 0x66ee4c94;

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
kppacket_t kppacket_rx, kppacket_tx;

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

  radio.setFrequency(868.02);
  radio.setBandwidth(250);        // 7.8, 10.4, 15.6, 20.8, 31.25, 41.7, 62.5, 125, 250, 500
  radio.setSpreadingFactor(7);   // 6 - 12
  radio.setCodingRate(5);
  radio.setSyncWord(0x14);        // set LoRa sync word to 0x14
  radio.setOutputPower(20);       // set output power to 10 dBm (accepted range is -3 - 17 dBm)
  radio.setPreambleLength(10);    // set LoRa preamble length to 15 symbols (accepted range is 6 - 65535)
  radio.setCRC(true);
}

kppacket_t TC_generateFrame(bool encryption, uint8_t arm, uint8_t trigger, uint8_t abort){
  static uint16_t packet_cnt = 0;

  kppacket_t packet;
  kppacket_header_t  * pHeader  = &(packet.header);
  kppacket_recu_tc_t * pPayload = (kppacket_recu_tc_t*)(packet.payload);

  memset(&packet, 0, sizeof(kppacket_t));
  packet.packet_len = sizeof(kppacket_header_t) + sizeof(kppacket_recu_tc_t);

  pHeader->packet_id.msg_type    = PACKET_RECU_TC;
  pHeader->packet_id.msg_ver     = 0;
  pHeader->packet_id.retransmit  = 0;
  pHeader->packet_id.encoded     = 0;
  pHeader->packet_id.redu        = 0;

  pHeader->dest_id = target_id & 0xFFFF;
  pHeader->sender_id = 0;
  pHeader->packet_no = packet_cnt++;
  pHeader->timestamp_ms = millis();
  pHeader->redu = 0;

  pPayload->seed = random(0, 255);

  pPayload->state_arm     = arm    ?1:0;
  pPayload->state_trigger = trigger?1:0;
  pPayload->state_abort   = abort  ?1:0;

  pPayload->force_ign1    = 0;
  pPayload->force_ign2    = 0;
  pPayload->force_servo1  = 0;
  pPayload->force_servo2  = 0;
  pPayload->force_servo3  = 0;

  pPayload->CRC16 = crc16((uint8_t*)pHeader, packet.packet_len-2);

  if(encryption == true){
    packet.header.packet_id.encoded = 1;

    Encryption_encode((uint8_t*)packet.payload, sizeof(kppacket_recu_tc_t));
  }

  return packet;
}

void LORA_TM_decode(){
  int packet_len = radio.getPacketLength();
    if(packet_len != (sizeof(kppacket_header_t) + sizeof(kppacket_recu_tm_t))){
      Serial.println("Wrong packet length!");
      return;
    }

    kppacket_t packet;
    kppacket_header_t  * pHeader  = &(packet.header);
    kppacket_recu_tm_t * pPayload = (kppacket_recu_tm_t*)(packet.payload);
  
    int16_t rxState = radio.readData((uint8_t*)pHeader, 0);
    if(rxState != RADIOLIB_ERR_NONE)
      return;

      // Reject packet from other targets
    if(pHeader->sender_id != (target_id & 0xFFFF)){
      Serial.println("Sender ID error!");
      return;
    }

    if(pHeader->packet_id.encoded){
      Encryption_decode((uint8_t*)pPayload, sizeof(kppacket_recu_tm_t));
      pHeader->packet_id.encoded = 0;
    }

    int16_t size = sizeof(kppacket_header_t) + sizeof(kppacket_recu_tm_t);
    uint16_t calc_crc16 = crc16((uint8_t*)pHeader, size-2);

    // Reject packets with invalid CRC
    if(pPayload->CRC16 != calc_crc16){
      Serial.println("CRC error!");
      return;
    }
    
    LED_LinkState = 1;
    if(pPayload->ign1_cont){
      LED_GreenState = 1;
      LED_RedState = 0;
    } else {
      LED_GreenState = 0;
      LED_RedState = 1;
    }
}

void LORA_srv(){
  static long LORA_loopTimer = millis();
   if ((millis() - LORA_loopTimer >= 10 00) || SW_CHANGE) {
    LORA_loopTimer = millis();
    SW_CHANGE = 0;
    RF_stateMachine_d = RF_TX_START;
   }

   kppacket_t kppacket_recu_tc;
   static long time_buffer = 0;
   
   switch(RF_stateMachine_d){
    case RF_IDLE:
      RF_stateMachine_d = RF_START_RX;
      break;
      
    case RF_TX_START:
      //Serial.print(F("RF_TX_START  "));
      //Serial.println(millis());
      kppacket_recu_tc = TC_generateFrame(false, SW_ARM, SW_IGN, SW_ABORT);
      radio.standby();
      radio.startTransmit((uint8_t*)(&kppacket_recu_tc.header), kppacket_recu_tc.packet_len, 0);
      time_buffer = millis();
      RF_stateMachine_d = RF_TX_IN_PROGRESS;
      break;
      
    case RF_TX_IN_PROGRESS:
      //Serial.println(F("RF_TX_IN_PROGRESS"));
      if(digitalRead(RADIO_DI0_PIN)){ //lub DIO1 - sprawdzić
        radio.finishTransmit();
        RF_stateMachine_d = RF_START_RX;
      }
      if((time_buffer+500) <= millis()){  //timeout
        Serial.println(F("TX timeout"));
        radio.finishTransmit();
        RF_stateMachine_d = RF_START_RX;
      }
      break;
      
    case RF_START_RX:
      //Serial.println(F("RF_START_RX"));
      radio.standby();
      radio.startReceive(); //lub SX127X_RXCONTINUOUS
      time_buffer = millis();
      RF_stateMachine_d = RF_RX_IN_PROGRESS;
      break;
      
    case RF_RX_IN_PROGRESS:
      //Serial.println(F("RF_RX_IN_PROGRESS"));
      if(digitalRead(RADIO_DI0_PIN)){ //lub DIO1 - sprawdzić
        radio.standby();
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
    {
      //Serial.println(F("RF_RX_DONE"));
      //dekodowanie odebranych danych
      LORA_TM_decode();
      RF_stateMachine_d = RF_IDLE;
    }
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
  
  Switch_srv();
  LORA_srv();
  LED_srv();
}
