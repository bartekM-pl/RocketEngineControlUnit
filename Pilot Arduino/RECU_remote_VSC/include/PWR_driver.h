#pragma once

void PWR_init(int pwr_pin);
void PWR_srv();
bool PWR_getState();
void PWR_sleep(int pin);