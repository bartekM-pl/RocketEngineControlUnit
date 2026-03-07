/*
 * kplora_packets_def.h
 *
 *  Created on: 4 sie 2024
 *      Author: Bartek
 */

#ifndef KPLORA_PACKETS_DEF_H_
#define KPLORA_PACKETS_DEF_H_

#include "encode.h"

// MSG types definition
typedef enum{
  PACKET_HEARTBEAT  = 0x00,
  PACKET_LEGACY_FULL  = 0xAA, // kppacket_payload_legacyfull_t
  PACKET_SENSORS    = 0x01, // kppacket_payload_rocket_meas_t
  PACKET_ADCS       = 0x02, // kppacket_payload_rocket_ADCS_t
  PACKET_TRACKER    = 0x03, // kppacket_payload_rocket_tracker_t
  PACKET_RECU_TC    = 0x80, // kppacket_recu_tc_t
  PACKET_RECU_TM    = 0x81, // kppacket_recu_tm_t
  PACKET_RECU_CFG   = 0x82, // kppacket_recu_cfg_t

  // Custom data packets
  PACKET_CUSTOM_8B  = 0xFC, // payload = 8B
  PACKET_CUSTOM_16B = 0xFB, // payload = 16B
  PACKET_CUSTOM_32B = 0xFC, // payload = 32B
  PACKET_CUSTOM_64B = 0xFD, // payload = 64B
  PACKET_CUSTOM_128B  = 0xFE, // payload = 128B
  PACKET_CUSTOM_240B  = 0xFF, // payload = 240B
} msg_type_e;

// Packet ID definition
typedef union{
  uint16_t ID;
  struct __attribute__((__packed__)){
    uint8_t msg_type;       // Message type
    uint8_t msg_ver   : 2;  // Message version (should be 0, for future use)
    uint8_t retransmit  : 1;  // Retransmission flag (1=ON, 0=OFF)
    uint8_t encoded   : 1;  // Data encryption (1=ON, 0=OFF)
    uint8_t redu    : 4;  // Redundant bits for future use
  };
} packet_id_t;

// Header structure
typedef struct __attribute__((__packed__)){
    packet_id_t packet_id;
    uint16_t sender_id;
    uint16_t dest_id;
    uint16_t packet_no;
    uint32_t timestamp_ms;
    uint16_t redu;
} kppacket_header_t;

// Sensors measurements
typedef struct __attribute__((__packed__)){
    int16_t vbat_100;    // Vbat*100 (min. -327V, max. 327V)

    int16_t accX_100;    // Acc*100 [g]
    int16_t accY_100;
    int16_t accZ_100;

    int16_t gyroX_10;    // Gyro*10 [deg/s]
    int16_t gyroY_10;
    int16_t gyroZ_10;

    uint16_t pressure;   // Pressure * 0.5 [Pa]

    int32_t lat;         // Latitude  [1e-7 deg]
    int32_t lon;         // Longitude [1e-7 deg]
    int32_t alti_gps;    // Height above ellipsoid [- mm]
    uint8_t sats_fix;    // 6b - sat_cnt + 2b fix
} kppacket_payload_rocket_meas_t;

// Min. telemetry for trackers
typedef struct __attribute__((__packed__)){
    uint8_t retransmission_cnt;
    uint8_t vbat_10;    // Battery voltage (in decivolts [V*10])
    int32_t lat;      // Latitude  [1e-7 deg]
    int32_t lon;      // Longitude [1e-7 deg]
    int16_t alti_gps; // Height above ellipsoid [x10m]
    uint8_t sats_fix; // 6b - sat_cnt + 2b fix
} kppacket_payload_rocket_tracker_t;

// Attitude, altitude, velocity, flight state
typedef struct __attribute__((__packed__)){
    uint8_t state;
    uint8_t flags;

  // Quaternions
    float q0;
    float q1;
    float q2;
    float q3;

    int16_t  tilt_100;       // Tilt*100 [deg]
    int16_t  velocity_10;    // Velocity*10 [m/s]
    uint16_t altitude;       // Altitude [m]
} kppacket_payload_rocket_ADCS_t;

// RECU command structure
typedef struct  __attribute__((__packed__)){
  //uint16_t ex_sender_id;
  //uint16_t ex_dest_id;
  uint8_t seed;

  uint8_t state_arm       :1;
  uint8_t state_trigger :1;
  uint8_t state_abort     :1;
  uint8_t                 :0;

  uint8_t force_ign1    :1;
  uint8_t force_ign2    :1;
  uint8_t force_servo1  :1;
  uint8_t force_servo2  :1;
  uint8_t force_servo3  :1;
  uint8_t         :0;

  uint16_t CRC16;
}  kppacket_recu_tc_t;

// RECU config structure
typedef struct __attribute__((__packed__)){
  //uint16_t ex_sender_id;
  //uint16_t ex_dest_id;
  uint8_t seed;

  uint16_t time_to_start_1s;
  uint16_t time_ign_to_mov_100ms;
  uint16_t servo1_min;
  uint16_t servo1_max;
  uint16_t servo2_min;
  uint16_t servo2_max;
  uint16_t servo3_min;
  uint16_t servo3_max;

  uint16_t CRC16;
}  kppacket_recu_cfg_t;

// RECU telemetry structure
typedef struct __attribute__((__packed__)){
  //uint16_t ex_sender_id;
  //uint16_t ex_dest_id;
  uint8_t seed;

  uint16_t Vbat_1000;

  uint8_t state_arm       :1;
  uint8_t state_trigger :1;
  uint8_t state_abort     :1;

  uint8_t state_mode    :1;
  uint8_t state_ign1    :1;
  uint8_t state_ign2    :1;
  uint8_t state_mov   :1;
  uint8_t                 :0;

  uint8_t ign1_state    :1;
  uint8_t ign1_cont     :1;
  uint8_t ign2_state    :1;
  uint8_t ign2_cont     :1;
  uint8_t servo1_pwr    :1;
  uint8_t servo23_pwr   :1;
  uint8_t               :0;

  uint8_t servo1;
  uint8_t servo2;
  uint8_t servo3;

  uint16_t CRC16;
} kppacket_recu_tm_t;

// Legacy header structure
typedef struct __attribute__((__packed__)){
    packet_id_t packet_id;
    uint16_t sender_id;
    uint16_t packet_no;
    uint32_t timestamp_ms;
} kppacket_legacyheader_t;

typedef struct __attribute__((__packed__)){
  uint8_t state;
  uint8_t flags;

  uint8_t vbat_10;  //Vbat*10

  int16_t accX_100; //Acc*100 [g]
  int16_t accY_100;
  int16_t accZ_100;

  int16_t gyroX_10; //Gyro*10 [deg/s]
  int16_t gyroY_10;
  int16_t gyroZ_10;

  int16_t tilt_100; //Tilt*100 [deg]
  float pressure;   //Pressure [Pa]
  int16_t velocity_10;  //Velocity*10 [m/s]
  uint16_t altitude;    //Altitude [m]

  int32_t lat;    //[1e-7 deg]
  int32_t lon;    //[1e-7 deg]
  int32_t alti_gps; //Height above ellipsoid [- mm]
  uint8_t sats_fix; //6b - sats + 2b fix
} kppacket_payload_legacyfull_t;

typedef struct __attribute__((__packed__)){
    uint8_t packet_len;
    union{
        struct{
            kppacket_header_t header;
            uint8_t  payload[255 - sizeof(kppacket_header_t)];
        };
       struct{
           kppacket_legacyheader_t legacyheader;
           uint8_t  legacypayload[255 - sizeof(kppacket_legacyheader_t)];
       };
    };
} kppacket_t;

uint8_t kplora_parser_PACKET_RECU_TC    (float RSSI, uint8_t * buf);
void kplora_parser_PACKET_RECU_TM   (float RSSI, uint8_t * buf);
void kplora_parser_PACKET_RECU_CFG    (float RSSI, uint8_t * buf);

#define WEAK __attribute__ ((weak))
WEAK void kplora_parser_PACKET_LEGACY_FULL  (float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_TRACKER    (float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_SENSORS    (float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_ADCS     (float RSSI, uint8_t * buf);
WEAK uint8_t kplora_parser_PACKET_RECU_TC   (float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_RECU_TM    (float RSSI, uint8_t * buf);
WEAK void kplora_parser_PACKET_RECU_CFG   (float RSSI, uint8_t * buf);

static volatile uint32_t own_id = 0;
static volatile uint16_t own_short_id = 0;
static volatile uint16_t KPLORA_packetCounter = 0;

void kplora_setOwnId(uint32_t id){
  own_id = id;
  own_short_id = id & 0xFFFF;

  uint64_t enc_key = ((uint64_t)id<<32) | id;
  Encryption_init(enc_key);
}

uint8_t kplora_packet_parser(uint8_t * buf, uint8_t len, float RSSI){
  uint8_t ret = 0;
  kppacket_header_t * pHeader   = (kppacket_header_t*)buf;

  if(pHeader->dest_id != own_short_id){
    return 0;
  }

  //Telemetry frame - full state
  if((pHeader->packet_id.msg_type) == PACKET_LEGACY_FULL)
    kplora_parser_PACKET_LEGACY_FULL(RSSI, buf);

  //Tracker frame - full state retransmitted
  if((pHeader->packet_id.msg_type) == PACKET_TRACKER)
    kplora_parser_PACKET_TRACKER(RSSI, buf);

  //Telemetry frame - sensors data
  if((pHeader->packet_id.msg_type) == PACKET_SENSORS)
    kplora_parser_PACKET_SENSORS(RSSI, buf);

  //Telemetry frame - ADCS
  if((pHeader->packet_id.msg_type) == PACKET_ADCS)
    kplora_parser_PACKET_ADCS(RSSI, buf);

  // RECU TeleCommand
  if((pHeader->packet_id.msg_type) == PACKET_RECU_TC)
    ret = kplora_parser_PACKET_RECU_TC(RSSI, buf);

  // RECU TeleCommand
  if((pHeader->packet_id.msg_type) == PACKET_RECU_TM)
    kplora_parser_PACKET_RECU_TM(RSSI, buf);

  // RECU Config
  else if((pHeader->packet_id.msg_type) == PACKET_RECU_CFG)
    kplora_parser_PACKET_RECU_CFG(RSSI, buf);

  return ret;
}


#endif /* KPLORA_PACKETS_DEF_H_ */
