#include "Arduino.h"

#include <Wire.h>
#include "SH1106Wire.h"
#include "SSD1306Wire.h"
#include "fonts_custom.h"
#include "OLED_driver.h"

#define I2C_SDA_PIN  4
#define I2C_SCL_PIN  5

static void OLED_drawGUI();
static void OLED_drawRadioStatus();
static void OLED_drawProgressBar(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t progress);
static void OLED_drawOwnBatteryStatus();
static void OLED_drawRecuBatteryStatus();
static void OLED_drawSeqState();
static void OLED_drawID();
static void OLED_drawIgnState();
static void OLED_drawNoConnection();

static SSD1306Wire  display1(0x3c, I2C_SDA_PIN, I2C_SCL_PIN);
static SH1106Wire   display2(0x3c, I2C_SDA_PIN, I2C_SCL_PIN);
static SH1106Wire * display = &display2;

static char buffer[128];

static long OLED_previousMillis = 0;
static long OLED_interval = 100;

static int OLED_Loop = 0;

// Data to be displayed
static uint8_t state_rssi_percentage = 0;
static int state_last_packet_time = 0;
static float state_packets_rate = 0.0f;
static bool state_connection_ok = false;
static float state_battery_own = 0.0f;
static float state_battery_recu = 0.0f;
static String state_seqstate = "";
static String state_targetID = "00:00:00:00";
static bool state_ign_cont = false;

bool OLED_init(){
    display = (SH1106Wire*)&display1;
    //display = (SH1106Wire*)&display2;

    bool ret = false;
    ret = display->init();
    display->flipScreenVertically();  
    display->setTextAlignment(TEXT_ALIGN_LEFT);
    display->setFont(ArialMT_Plain_10);
    //display->invertDisplay();
    display->clear();
    display->drawXbm(0, 0, 128, 64, splash);
    display->display();
    Serial.println(F("SSD1306 ready!"));
    OLED_Loop = millis() + 3000;
    
    return ret;
}

void OLED_srv(){
    if (millis() - OLED_Loop >= 100) {
        OLED_Loop = millis();

        // Refresh OLED
        display->clear();
        OLED_drawGUI();
        display->display();
    }
}

void OLED_powerOffScreen(){
    display->clear();
    display->setColor(WHITE);
    display->setTextAlignment(TEXT_ALIGN_CENTER);
    display->setFont(ArialMT_Bold_20); 
    display->drawString(63, 0, "Good");
    display->drawString(63, 32, "Bye");
    display->display();
}

void OLED_setRadioStatus(float rssi, int last_packet_time, float packets_rate){
    float RSSI_percentage = 100.0f * (164.0f + rssi) / 100.0f;
  	if(RSSI_percentage < 0.0f)   RSSI_percentage = 0.0f;
  	if(RSSI_percentage > 100.0f) RSSI_percentage = 100.0f;

    state_rssi_percentage = RSSI_percentage;
    state_last_packet_time = last_packet_time;
    state_packets_rate = packets_rate;

    state_connection_ok = false;
    if((millis() - state_last_packet_time) < 2000){
        state_connection_ok = true;
    }
}

void OLED_setBatteryStatus(float own_voltage, float recu_voltage){
    state_battery_own  = own_voltage;
    state_battery_recu = recu_voltage;
}

void OLED_setSeqState(String state){
    state_seqstate = state;
}

void OLED_setTargetIdStatus(uint32_t id){
    char hexString[18];  // XX:XX:XX:XX + null terminator

    sprintf(hexString, "%02X : %02X : %02X : %02X", 
                                (id >> 24) & 0xFF,   // Extract highest byte
                                (id >> 16) & 0xFF,   // Extract second byte
                                (id >> 8 ) & 0xFF,   // Extract third byte
                                (id      ) & 0xFF);  // Extract lowest byte
    state_targetID = String(hexString);
}

void OLED_setIgnStatus(bool ign_cont){
    state_ign_cont = ign_cont;
}

static void OLED_drawGUI(){
    OLED_drawRadioStatus();
    OLED_drawOwnBatteryStatus();

    if(state_connection_ok){
        OLED_drawRecuBatteryStatus();
        OLED_drawSeqState();
        OLED_drawID();
        OLED_drawIgnState();
    }
    else{
        OLED_drawNoConnection();
    }
}

static void OLED_drawRadioStatus(){
    OLED_drawProgressBar(0, 0, 72, 7, state_rssi_percentage);  // Dodać obsługę RSSI -> state_rssi_percentage
    display->setColor(WHITE);
    display->setTextAlignment(TEXT_ALIGN_RIGHT);
    display->setFont(ArialMT_Plain_10_fixed); 

    unsigned long dT = (millis() - state_last_packet_time) / 1000;
    if(dT > 5){
        display->drawStringf(127, 0, buffer, "%ds ", dT);
    }
    else{
        display->drawStringf(127, 0, buffer, "%3.0f Ppm", state_packets_rate);
    }
}

static void OLED_drawProgressBar(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t progress){
  uint16_t radius = height / 2;
  uint16_t xRadius = x + radius;
  uint16_t yRadius = y + radius;
  uint16_t doubleRadius = 2 * radius;
  uint16_t innerRadius = radius - 2;

  display->setColor(WHITE);
  uint16_t maxProgressWidth = (width - doubleRadius + 1) * progress / 100;
  display->fillRect(x, y, maxProgressWidth, height);
  display->drawHorizontalLine(x, y + radius, width);

  display->setColor(BLACK);
  for(uint8_t i=0; (i*8) < width; i++){
    //drawVerticalLine(x + 8*i, y, height);
    display->drawLine(x + 8*i, y,            x + 8*i + 4,     y + radius);
    display->drawLine(x + 8*i, y+height-1,   x + 8*i + 4,     y + radius);
    display->drawLine(x + 8*i+1, y,          x + 8*i + 4 + 1, y + radius);
    display->drawLine(x + 8*i+1, y+height-1, x + 8*i + 4 + 1, y + radius);
  }

  display->setColor(WHITE);
}

static void OLED_drawOwnBatteryStatus(){
    display->setColor(WHITE);
    display->setTextAlignment(TEXT_ALIGN_LEFT);
    display->setFont(ArialMT_Plain_10); 
    display->drawString(0, 7, "Remote");

    display->setTextAlignment(TEXT_ALIGN_RIGHT);
    display->drawStringf(67, 7, buffer,"%2.2fV", state_battery_own);
}

static void OLED_drawRecuBatteryStatus(){
    display->setColor(WHITE);
    display->setTextAlignment(TEXT_ALIGN_LEFT);
    display->setFont(ArialMT_Plain_10); 
    display->drawString(0, 17, "RECU");

    display->setTextAlignment(TEXT_ALIGN_RIGHT);
    display->drawStringf(67, 17, buffer,"%2.2fV", state_battery_recu);
}

static void OLED_drawSeqState(){
    static int state_blink_cnt = 0;
    static bool blink = true;
    static int blink_delay = 300;

    if(state_seqstate == "ARMED"){
        if (millis() - state_blink_cnt >= blink_delay) {
            state_blink_cnt = millis();
            if(blink){
                blink = false;
                blink_delay = 200;
            }
            else{
                blink = true;
                blink_delay = 1000;
            }
        }
        if(blink){
            display->setColor(WHITE);
            display->setTextAlignment(TEXT_ALIGN_CENTER);
            display->setFont(ArialMT_Bold_24); 
            display->drawString(64, 36, state_seqstate);
        }
    }
    else {
        display->setColor(WHITE);
        display->setTextAlignment(TEXT_ALIGN_CENTER);
        display->setFont(ArialMT_Plain_24); 
        display->drawString(64, 42, state_seqstate);
    }
}

static void OLED_drawID(){
    display->setColor(WHITE);
    display->setFont(ArialMT_Bold_15);
    display->setTextAlignment(TEXT_ALIGN_CENTER);
    display->drawString(64, 26, state_targetID);
}

static void OLED_drawIgnState(){
    static int ign_blink_cnt = 0;
    static bool draw_background = false;

    if(!state_ign_cont){
        if (millis() - ign_blink_cnt >= 200) {
            ign_blink_cnt = millis();
            draw_background = !draw_background;
        }

        if(draw_background){
            display->fillRect(70, 9, 58, 20);
        }
    }

    
    display->setColor(INVERSE);
    display->setFont(ArialMT_Bold_15);
    display->setTextAlignment(TEXT_ALIGN_CENTER);
    display->drawString(99, 9, state_ign_cont?"IGN OK":"No IGN");
}

static void OLED_drawNoConnection(){
    static int ign_blink_cnt = 0;
    static bool draw_background = false;

    if (millis() - ign_blink_cnt >= 200) {
        ign_blink_cnt = millis();
        draw_background = !draw_background;
    }

    if(draw_background){
        display->fillRect(0, 22, 128, 42);
    }

    display->setColor(INVERSE);
    display->setTextAlignment(TEXT_ALIGN_CENTER);
    display->setFont(ArialMT_Bold_20); 
    display->drawString(64, 18, "NOT");
    display->drawString(64, 42, "CONNECTED");
}