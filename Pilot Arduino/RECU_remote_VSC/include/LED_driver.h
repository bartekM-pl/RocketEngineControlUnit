#pragma once

typedef enum{
    LED_GREEN,
    LED_BLUE,
    LED_BOARD
} LED_e;

void LED_init(int led_green, int led_blue, int led_board);
void LED_srv();
void LED_set(LED_e led, int led_state);