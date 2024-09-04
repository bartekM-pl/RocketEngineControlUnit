#include <Arduino.h>
#include "BOARD.h"
#include "esp_log.h"
#include "OLED_driver.h"
#include "driver/rtc_io.h"
#include "LORA_driver.h"
#include "PWR_driver.h"

static int pwr_sw_pin = -1;
static int cnt_shutdown = 0;

void PWR_sleep(int pin);

void PWR_init(int pin){
    pwr_sw_pin = pin;
    pinMode(pwr_sw_pin, INPUT_PULLUP);
}

void PWR_srv(){
    // Execute every 100ms
    static long srv_timer = millis();
    if (millis() - srv_timer >= 100) {
        srv_timer = millis();
    }
    else{
        return;
    }

    // Read PWR Switch state
    bool sw_state = digitalRead(pwr_sw_pin);

    if(sw_state){
        if(cnt_shutdown < 20)
            cnt_shutdown++;
    }
    else
    {
        cnt_shutdown = 0;
    }

    if(cnt_shutdown >= 20){
        OLED_powerOffScreen();
        PWR_sleep(SWITCH_PWR_PIN);
    }
}

bool PWR_getState(){
    return !digitalRead(pwr_sw_pin);
}

void PWR_sleep(int pin){
    gpio_num_t rtc_pin = (gpio_num_t)pin;

    pinMode(VEXT_EN_PIN, INPUT);
    pinMode(VBAT_MEAS_EN, INPUT);
    LORA_SLEEP();

    // Init RTC GPIO - digital input with pullup
    rtc_gpio_deinit(rtc_pin);
    rtc_gpio_pulldown_en(rtc_pin);

    // Init Deep Sleep
    ESP_ERROR_CHECK(esp_sleep_enable_ext0_wakeup(rtc_pin, 0)); //1 = High, 0 = Low
    ESP_ERROR_CHECK(rtc_gpio_pullup_en(rtc_pin));
    ESP_ERROR_CHECK(rtc_gpio_pulldown_dis(rtc_pin));

    // Disconnect GPIO8 - LORA CS with external pullup
    //ESP_ERROR_CHECK(rtc_gpio_isolate(GPIO_NUM_8));
    
    Serial.println("Going to sleep now");
    // Enter light sleep
    esp_light_sleep_start();
    Serial.println("Exit sleep");

    pinMode(VEXT_EN_PIN, OUTPUT);
    pinMode(VBAT_MEAS_EN, OUTPUT);
    delay(1000);
    LORA_exitSleep();
    OLED_init();
}