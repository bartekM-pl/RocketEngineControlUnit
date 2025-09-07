#include "Arduino.h"
#include <RadioLib.h>
#include "LED_driver.h"
#include "BOARD.h"
#include "kplora_packets_def.h"
#include "crc.h"
#include "encryption.h"
#include "LORA_driver.h"


static uint8_t DIO1_PIN = -1;
SPIClass* hspi = new SPIClass(FSPI);
static SX1262 radio = new Module(RADIO_CS_PIN, RADIO_DI1_PIN, RADIO_RST_PIN, RADIO_BUSY_PIN, *hspi);
static uint32_t target_id = 0;

static bool SW_ARM_state   = false;
static bool SW_IGN_state   = false;
static bool SW_ABORT_state = false;

static RF_stateMachine_t RF_stateMachine_d = RF_IDLE;

static float state_rssi = -200.0f;
static float state_packetrate = 0.0f;
static uint16_t packetCounter[5] = {0,0,0,0,0};
static float state_recu_vbat = 0.0f;
static bool state_recu_ign1_cont = false;
static bool state_recu_ign2_cont = false;
static bool state_recu_MOV_open = false;
static int last_packet_time_ms = 0;

void LORA_RST(){
  // Force reset before init
  pinMode(RADIO_RST_PIN, OUTPUT);
  digitalWrite(RADIO_RST_PIN, LOW);
  delay(1);
  digitalWrite(RADIO_RST_PIN, HIGH);
  delay(100);
  pinMode(RADIO_RST_PIN, INPUT);
  Serial.println(F("LORA Reset done"));
}

void LORA_SLEEP(){
  radio.sleep();
  Serial.println(F("LORA Sleep mode"));
}

void LORA_exitSleep(){
  pinMode(RADIO_CS_PIN, OUTPUT);
  digitalWrite(RADIO_CS_PIN, LOW);
  delay(1);
  digitalWrite(RADIO_CS_PIN, HIGH);
  delay(10);
  Serial.println(F("LORA Exit Sleep"));
}

void LORA_init(uint8_t cs_pin, uint8_t dio1_pin, uint8_t rst_pin, uint8_t busy_pin){
  // Init Lora SPI pins
  Serial.println(F("SPI Initializing ... "));
  hspi->begin(SCK, MISO, MOSI, SS);

  // Init new RadioLib object
  DIO1_PIN = RADIO_DI1_PIN;

  // initialize SX1262 with default settings
  Serial.print(F("[SX1262] Initializing ... "));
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
  radio.setSpreadingFactor(5);    // 5 - 12
  radio.setCodingRate(5);
  //radio.setSyncWord(0x14);      // set LoRa sync word to 0x14
  radio.setOutputPower(20);       // set output power to 20 dBm (accepted range is -3 - 22 dBm)
  radio.setPreambleLength(10);    // set LoRa preamble length to 10 symbols (accepted range is 6 - 65535)
  radio.setPaRampTime(RADIOLIB_SX126X_PA_RAMP_10U);
  radio.setCRC(true);
  radio.setDio2AsRfSwitch(true);

  pinMode(RADIO_DI1_PIN, INPUT_PULLUP);
}

void LORA_setTargetID(uint32_t val){
  target_id = val;
  uint64_t enc_key = ((uint64_t)val<<32) | val;
  Encryption_init(enc_key);
}

uint32_t LORA_getTargetID(){
  return target_id;
}

static int8_t TC_frameCRC(uint8_t * buf, uint8_t len){
  uint8_t res = 0;
  for(uint8_t i=0; i<len; i++){
    res ^= *(buf++);
  }

  return res;
}

static kppacket_t TC_generateFrame(bool encryption, uint8_t arm, uint8_t trigger, uint8_t abort){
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

  pPayload->seed = radio.randomByte(); //takes ~10ms

	pPayload->state_arm     = arm    ?1:0;
	pPayload->state_trigger = trigger?1:0;
	pPayload->state_abort   = abort  ?1:0;

	pPayload->force_ign1		= 0;
	pPayload->force_ign2		= 0;
	pPayload->force_servo1	= 0;
	pPayload->force_servo2	= 0;
	pPayload->force_servo3	= 0;

	pPayload->CRC16 = crc16((uint8_t*)pHeader, packet.packet_len-2);

  //Serial.printf("Arm: %i, Fire: %i, Abort: %i\n", pPayload->state_arm , pPayload->state_trigger, pPayload->state_abort);

  if(encryption == true){
    packet.header.packet_id.encoded = 1;

    Encryption_encode((uint8_t*)packet.payload, sizeof(kppacket_recu_tc_t));
  }

  return packet;
}

void LORA_setSwitchState(bool sw_arm, bool sw_ign, bool mov, bool abort){
    SW_ARM_state = sw_arm;
    SW_IGN_state = sw_ign;
    SW_ABORT_state = abort;
}

static void LORA_TX_ERROR(int state){
  if (state == RADIOLIB_ERR_NONE) {
    // the packet was successfully transmitted
    Serial.println(F("TX success!"));

    // print measured data rate
    Serial.print(F("[SX1262] Datarate:\t"));
    Serial.print(radio.getDataRate());
    Serial.println(F(" bps"));

  } else if (state == RADIOLIB_ERR_PACKET_TOO_LONG) {
    // the supplied packet was longer than 256 bytes
    Serial.println(F("too long!"));

  } else if (state == RADIOLIB_ERR_TX_TIMEOUT) {
    // timeout occured while transmitting packet
    Serial.println(F("timeout!"));

  } else {
    // some other error occurred
    Serial.print(F("failed, code "));
    Serial.println(state);

  }
}

float LORA_getLastRSSI(){
  return state_rssi;
}

float LORA_getPacketRate(){
  return state_packetrate;
}

static void LORA_parseTM(){
  int packet_len = radio.getPacketLength();

  // Reject packets with invalid length
  if(packet_len != (sizeof(kppacket_header_t) + sizeof(kppacket_recu_tm_t))){
    Serial.printf("Wrong packet length! Received: %i bytes. Should be: %i bytes.\n", packet_len, (sizeof(kppacket_header_t) + sizeof(kppacket_recu_tm_t)));
    return;
  }
  
  kppacket_t packet;
  kppacket_header_t  * pHeader  = &(packet.header);
  kppacket_recu_tm_t * pPayload = (kppacket_recu_tm_t*)(packet.payload);

  int16_t rxState = radio.readData((uint8_t*)pHeader, 0);
  //Serial.printf("RX state: %i\n", rxState);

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
	volatile uint16_t calc_crc16 = crc16((uint8_t*)pHeader, size-2);

  // Reject packets with invalid CRC
	if(pPayload->CRC16 != calc_crc16){
    Serial.println("CRC error!");
		return;
  }

  state_rssi = radio.getRSSI();
  packetCounter[0]++;
  last_packet_time_ms = millis();
  LED_set(LED_BLUE, 1);
  if(pPayload->ign1_cont){
    LED_set(LED_GREEN, 1);
  } else {
    LED_set(LED_GREEN, 0);
  }

  

  // Parse TM to variables
  state_recu_vbat = (float)(pPayload->Vbat_1000) / 1000.0f;
  state_recu_ign1_cont = pPayload->ign1_cont;
  state_recu_ign2_cont = pPayload->ign2_cont;
  state_recu_MOV_open  = pPayload->state_mov;
}

float LORA_getRecuState_vbat(){
  if((last_packet_time_ms + 2000) < millis())
    return 0.0f;
  
  return state_recu_vbat;
}

bool LORA_getRecuState_ign1_cont(){
  if((last_packet_time_ms + 2000) < millis())
    return 0;
  
  return state_recu_ign1_cont;
}

static void LORA_PacketCounter(){
    unsigned long currentMillis = millis();
    static long LORA_counter_previousMillis = 0;
    static long LORA_counter_interval = 1000;

    if((currentMillis - LORA_counter_previousMillis) > LORA_counter_interval) {
        LORA_counter_previousMillis = currentMillis;
        
        uint32_t packet_sum = packetCounter[0] + packetCounter[1] + packetCounter[2];

        packetCounter[2] = packetCounter[1];
        packetCounter[1] = packetCounter[0];
        packetCounter[0] = 0;

        state_packetrate = (((float)packet_sum) / 3.0f * 60.0f);   //Packets per minute
    }
}

void LORA_srv(bool new_cmd){
  int state = 0;
  static long LORA_loopTimer = millis();

  LORA_PacketCounter();

   if ((millis() - LORA_loopTimer >= 1000) || new_cmd) {
    LORA_loopTimer = millis();
    if(RF_stateMachine_d == RF_RX_IN_PROGRESS){
      state_rssi = -200.0f;
    }
    RF_stateMachine_d = RF_TX_START;
   }
   
   kppacket_t kppacket_recu_tc;
   static long time_buffer = 0;
   
   switch(RF_stateMachine_d){
    case RF_IDLE:
      //RF_stateMachine_d = RF_START_RX;
      break;
      
    case RF_TX_START:
      //Serial.println("");
      //Serial.println(F("RF_TX_START  "));
      //Serial.println(millis());
      kppacket_recu_tc = TC_generateFrame(true, SW_ARM_state, SW_IGN_state, SW_ABORT_state);
      radio.standby();
      state = radio.startTransmit((uint8_t*)(&kppacket_recu_tc.header), kppacket_recu_tc.packet_len, 0);
      //LORA_TX_ERROR(state);
      //Serial.println(F("RF_TX_START Sending... ")); 
      time_buffer = millis();
      RF_stateMachine_d = RF_TX_IN_PROGRESS;
      break;
      
    case RF_TX_IN_PROGRESS:
      if(digitalRead(DIO1_PIN)){ //lub DIO1 - sprawdzić
        radio.finishTransmit();
        RF_stateMachine_d = RF_START_RX;
      }
      if((time_buffer+500) <= millis()){  //timeout
        //Serial.println(F("TX timeout"));
        radio.finishTransmit();
        RF_stateMachine_d = RF_START_RX;
      }
      break;
      
    case RF_START_RX:
      //Serial.println(F("RF_START_RX command"));
      radio.standby();
      state = radio.startReceive();
      time_buffer = millis();
      RF_stateMachine_d = RF_RX_IN_PROGRESS;
      break;
      
    case RF_RX_IN_PROGRESS:
      //Serial.println(F("RF_RX_IN_PROGRESS"));
      if(digitalRead(DIO1_PIN)){ //lub DIO1 - sprawdzić
        radio.standby();
        RF_stateMachine_d = RF_RX_DONE;
      }
      if((time_buffer+1000) <= millis()){  //timeout
        RF_stateMachine_d = RF_RX_TIMEOUT;
      }
      break;
      
    case RF_RX_TIMEOUT:
      //Serial.println(F("RF_RX_TIMEOUT"));
      RF_stateMachine_d = RF_IDLE;
      break;
      
    case RF_RX_DONE:
      //Serial.println(F("RF_RX_DONE"));
      //dekodowanie odebranych danych
      LORA_parseTM();
      
      RF_stateMachine_d = RF_IDLE;
      break;

    default:
      Serial.println(F("default"));
      break;
   }
}