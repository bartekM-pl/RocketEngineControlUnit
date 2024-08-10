#include <Arduino.h>

#include "VBAT_driver.h"

static int vbat_pin = -1;

void VBAT_init(int adc_pin){
    vbat_pin = adc_pin;

    adcAttachPin(vbat_pin);
    analogSetClockDiv(255); // 1338mS
}

float VBAT_get(){
    float raw = (float)analogReadMilliVolts(vbat_pin);
    return (raw*4.902f) / 1000.0f;
}

// TODO przetestować dokładność itp