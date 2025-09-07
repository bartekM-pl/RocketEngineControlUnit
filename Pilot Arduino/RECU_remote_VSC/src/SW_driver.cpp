#include <Arduino.h>
#include "BOARD.h"
#include "esp_log.h"
#include "SW_driver.h"

#define SW_DET_CNT 1
#define SW_DET_CNT_MAX 20

static int sw_pin_ign = -1;
static int sw_pin_arm = -1;
static int sw_pin_fun = -1;

static int sw_cnt_ign = 0;
static int sw_cnt_arm = 0;
static int sw_cnt_fun = 0;

static sw_state_t sw_pressed_ign   = SW_IDLE;
static sw_state_t sw_pressed_arm   = SW_IDLE;
static sw_state_t sw_pressed_fun   = SW_IDLE;
static sw_state_t sw_pressed_abort = SW_IDLE;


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
    bool sw_ign_state = !digitalRead(sw_pin_ign);
    bool sw_arm_state = !digitalRead(sw_pin_arm);
    bool sw_fun_state = !digitalRead(sw_pin_fun);
    (sw_ign_state)?((sw_cnt_ign < SW_DET_CNT_MAX)?(sw_cnt_ign++):(sw_cnt_ign)):(sw_cnt_ign = 0);
    (sw_arm_state)?((sw_cnt_arm < SW_DET_CNT_MAX)?(sw_cnt_arm++):(sw_cnt_arm)):(sw_cnt_arm = 0);
    (sw_fun_state)?((sw_cnt_fun < SW_DET_CNT_MAX)?(sw_cnt_fun++):(sw_cnt_fun)):(0);

    #ifdef CFG_ABORT_SUPPORT
    //ABORT state
    if(sw_ign_state && sw_arm_state)
        sw_pressed_abort = SW_PRESSED;
    #endif

    // Pressed handler
    // IGN switch
    if((sw_pressed_ign == SW_IDLE)
        && (sw_cnt_ign >= SW_DET_CNT)){
            sw_pressed_ign = SW_PRESSED;
    }

    if((sw_pressed_ign == SW_PRESSED_USED)
        && (!sw_ign_state)){
            sw_pressed_ign = SW_IDLE;
            sw_cnt_ign = 0;
    }

    // ARM switch
    if((sw_pressed_arm == SW_IDLE)
        && (sw_cnt_arm >= SW_DET_CNT_MAX)){
            sw_pressed_arm = SW_PRESSED;
    }

    if((sw_pressed_arm == SW_PRESSED_USED)
        && (!sw_arm_state == 0)){
            sw_pressed_arm = SW_IDLE;
            sw_cnt_arm = 0;
    }

    // FUN switch - handle short and long press
    if(sw_pressed_fun == SW_IDLE){
        if(!sw_fun_state && (sw_cnt_fun >= SW_DET_CNT)){
            sw_pressed_fun = SW_PRESSED;
        }

        if(sw_cnt_fun >= SW_DET_CNT_MAX){
            sw_pressed_fun = SW_LONG_PRESSED;
        }      
    }

    if((sw_pressed_fun == SW_PRESSED_USED)
        && (!sw_fun_state)){
            sw_pressed_fun = SW_IDLE;
            sw_cnt_fun = 0;
    }

    //Serial.printf("%i, %i, %i\n", sw_cnt_ign, sw_cnt_arm, sw_cnt_fun);
}

bool SW_getIGN(){
    // Switch pressed and not handled
    if(sw_pressed_ign == SW_PRESSED){
        sw_pressed_ign = SW_PRESSED_USED;
        Serial.println("IGN event");
        return true;
    }

    return false;
}

bool SW_getARM(){
    // Switch pressed and not handled
    if(sw_pressed_arm == SW_PRESSED){
        sw_pressed_arm = SW_PRESSED_USED;
        Serial.println("ARM event");
        return true;
    }

    return false;
}

bool SW_getFUN_short(){
    // Switch pressed and not handled
    if(sw_pressed_fun == SW_PRESSED){
        sw_pressed_fun = SW_PRESSED_USED;
        Serial.println("FUN short event");
        return true;
    }

    return false;
}

bool SW_getFUN_long(){
    // Switch pressed and not handled
    if(sw_pressed_fun == SW_LONG_PRESSED){
        sw_pressed_fun = SW_PRESSED_USED;
        Serial.println("FUN long event");
        return true;
    }

    return false;
}

bool SW_getABORT(){
    if(sw_pressed_abort == SW_PRESSED){
        Serial.println("ABORT event");
        return true;
    }

    return false;
}