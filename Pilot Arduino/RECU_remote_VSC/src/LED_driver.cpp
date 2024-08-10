#include <Arduino.h>

#include "esp_log.h"
#include "utils.h"
#include "LED_driver.h"


static uint32_t LED_LoopBlinker = 0;
static uint32_t LED_LinkBlinker = 0;

static uint8_t  LED_BoardState = 0;
static uint8_t  LED_LinkState = 0;
static uint8_t  LED_GreenState = 0;

static int led_green_pin = -1;
static int led_blue_pin = -1;
static int led_board_pin = -1;


void LED_init(int led_green, int led_blue, int led_board){
    led_green_pin   = led_green;  
    led_blue_pin    = led_blue;
    led_board_pin   = led_board;

    pinMode(led_green_pin, OUTPUT);
    pinMode(led_blue_pin,  OUTPUT);
    pinMode(led_board_pin, OUTPUT);

    digitalWrite(led_green_pin, LOW);
    digitalWrite(led_blue_pin,  LOW);
    digitalWrite(led_board_pin, LOW);

    LED_LoopBlinker = millis();
}

void LED_srv(){
  if (millis() - LED_LoopBlinker >= 300) {
    LED_LoopBlinker = millis();
    digitalWrite(LED_BOARD, !digitalRead(LED_BOARD));
  }

//------------ BLUE LED handler -------------------
  if(LED_LinkState){
    LED_LinkState = 0;
    LED_LinkBlinker = millis();
    digitalWrite(led_blue_pin, 1);
  } else {
    if(millis() - LED_LinkBlinker >= 50)
      digitalWrite(led_blue_pin, 0);
  }

//------------ GREEN LED handler -------------------
  if(LED_GreenState){
    digitalWrite(led_green_pin, 1);
  }
  else{
    digitalWrite(led_green_pin, 0);
  }
}




// TODO
void LED_set(LED_e led, int led_state){
    uint8_t * pled_state = NULL;

    switch(led){
        case LED_GREEN:
            pled_state = &LED_GreenState;
            break;
        case LED_BLUE:
            pled_state = &LED_LinkState;
            break;
        case LED_BOARD:
            pled_state = &LED_BoardState;
            break;
    }

    *pled_state = (uint8_t)(led_state>0);
}



