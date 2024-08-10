#include <Arduino.h>

#include "esp_log.h"
#include "utils.h"
#include "SW_driver.h"

#define SW_DET_CNT 1

static int sw_pin_ign = -1;
static int sw_pin_arm = -1;
static int sw_pin_fun = -1;

static int sw_cnt_ign = 0;
static int sw_cnt_arm = 0;
static int sw_cnt_fun = 0;

static sw_state_t sw_pressed_ign = SW_IDLE;
static sw_state_t sw_pressed_arm = SW_IDLE;
static sw_state_t sw_pressed_fun = SW_IDLE;


void SW_init(int pin_trig0, int pin_trig1, int pin_fun){
    sw_pin_ign = pin_trig0;
    sw_pin_arm = pin_trig1;
    sw_pin_fun = pin_fun;
    
    pinMode(sw_pin_ign, INPUT_PULLUP);
    pinMode(sw_pin_arm, INPUT_PULLUP);
    pinMode(sw_pin_fun, INPUT_PULLUP);
}

void SW_srv(){
    // Execute every 100ms
    static long srv_timer = millis();
    if (millis() - srv_timer >= 100) {
        srv_timer = millis();
    }
    else{
        return;
    }

    // Debouncing
    (!digitalRead(sw_pin_ign))?((sw_cnt_ign < SW_DET_CNT)?(sw_cnt_ign++):(sw_cnt_ign)):(sw_cnt_ign = 0);
    (!digitalRead(sw_pin_arm))?((sw_cnt_arm < SW_DET_CNT)?(sw_cnt_arm++):(sw_cnt_arm)):(sw_cnt_arm = 0);
    (!digitalRead(sw_pin_fun))?((sw_cnt_fun < SW_DET_CNT)?(sw_cnt_fun++):(sw_cnt_fun)):(sw_cnt_fun = 0);


    // Pressed handler
    // IGN switch
    if((sw_pressed_ign == SW_IDLE)
        && (sw_cnt_ign >= SW_DET_CNT)){
            sw_pressed_ign = SW_PRESSED;
    }

    if((sw_pressed_ign == SW_PRESSED_USED)
        && (sw_cnt_ign == 0)){
            sw_pressed_ign = SW_IDLE;
    }

    // ARM switch
    if((sw_pressed_arm == SW_IDLE)
        && (sw_cnt_arm >= SW_DET_CNT)){
            sw_pressed_arm = SW_PRESSED;
    }

    if((sw_pressed_arm == SW_PRESSED_USED)
        && (sw_cnt_arm == 0)){
            sw_pressed_arm = SW_IDLE;
    }

    // FUN switch
    if((sw_pressed_fun == SW_IDLE)
        && (sw_cnt_fun >= SW_DET_CNT)){
            sw_pressed_fun = SW_PRESSED;
    }

    if((sw_pressed_fun == SW_PRESSED_USED)
        && (sw_cnt_fun == 0)){
            sw_pressed_fun = SW_IDLE;
    }

    //Serial.printf("%i, %i, %i\n", sw_cnt_ign, sw_cnt_arm, sw_cnt_fun);
}

bool SW_getIGN(){
    // Switch pressed and not handled
    if(sw_pressed_ign == SW_PRESSED){
        sw_pressed_ign = SW_PRESSED_USED;
        return true;
    }

    return false;
}

bool SW_getARM(){
    // Switch pressed and not handled
    if(sw_pressed_arm == SW_PRESSED){
        sw_pressed_arm = SW_PRESSED_USED;
        return true;
    }

    return false;
}

bool SW_getFUN(){
    // Switch pressed and not handled
    if(sw_pressed_fun == SW_PRESSED){
        sw_pressed_fun = SW_PRESSED_USED;
        return true;
    }

    return false;
}