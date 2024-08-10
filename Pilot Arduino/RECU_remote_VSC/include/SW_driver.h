#pragma once


typedef enum{
    SW_IDLE,
    SW_PRESSED,
    SW_PRESSED_USED
} sw_state_t;

void SW_init(int, int, int);
void SW_srv();
bool SW_getIGN();
bool SW_getARM();
bool SW_getFUN();