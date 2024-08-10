#include "Arduino.h"

#include <Wire.h>
#include "SH1106Wire.h"
#include "SSD1306Wire.h"
#include "OLED_driver.h"

#define I2C_SDA_PIN  4
#define I2C_SCL_PIN  5

static SSD1306Wire  display1(0x3c, I2C_SDA_PIN, I2C_SCL_PIN);
static SH1106Wire   display2(0x3c, I2C_SDA_PIN, I2C_SCL_PIN);
static SH1106Wire * display = &display2;

static char buffer[128];

static long OLED_previousMillis = 0;
static long OLED_interval = 100;

bool OLED_init(){
    display = (SH1106Wire*)&display1;
    //display = (SH1106Wire*)&display2;

    bool ret = false;
    ret = display->init();
    display->flipScreenVertically();  
    display->setTextAlignment(TEXT_ALIGN_LEFT);
    display->setFont(ArialMT_Plain_10);
    display->clear();
    display->drawXbm(0, 0, 128, 64, splash);
    display->display();
    Serial.println(F("SSD1306 ready!"));
    
    return ret;
}