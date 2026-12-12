#include "ifusi_timer.h"
#include "esp_timer.h"
#include "ifusi_error.h"
#include "ifusi_gpio.h"

const char *timer_tag = "ifusi_timer";

#define TIMER_PERIOD_US 1000 // 1 kHz timer period in microseconds


volatile uint64_t TimerCounter = 0x00;
volatile bool toggle_display = false;
volatile uint16_t blink_modulus = 500; // Default to 500 ms blink interval

void IRAM_ATTR timerCallback(void* arg);

esp_timer_handle_t timer_handle = NULL;
esp_timer_create_args_t timer_config = {
    .arg = NULL,
    .callback = timerCallback,
    .name = "LED TIMER",
    .skip_unhandled_events = true
};


void timerCallback(void* arg)
{
    TimerCounter++;
    if(blink_modulus > 0 && (TimerCounter % blink_modulus) == 0)
    {
        if (toggle_display) {
            setPhaseLedHigh();
        }
        else {
            setPhaseLedLow();
        }

        toggle_display = !toggle_display;
    }    
}

void configure_ifusi_timer(void)
{
    blink_modulus = 500;
    ESP_ERROR_CHECK(esp_timer_create(&timer_config, &timer_handle));
    esp_timer_start_periodic(timer_handle, TIMER_PERIOD_US);
}