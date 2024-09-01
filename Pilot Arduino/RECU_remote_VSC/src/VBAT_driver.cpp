#include <Arduino.h>

#include "VBAT_driver.h"

static int vbat_pin = -1;

void VBAT_init(int adc_pin, int adc_en_pin){
    vbat_pin = adc_pin;

    adcAttachPin(vbat_pin);
    analogSetClockDiv(255); // 1338mS

    pinMode(adc_en_pin, OUTPUT);
    digitalWrite(adc_en_pin, LOW);
}

float VBAT_get(){
    float raw = (float)analogReadMilliVolts(vbat_pin);
    return (raw*4.902f) / 1000.0f;
}

// TODO przetestować dokładność itp