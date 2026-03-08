#ifndef __MAIN_H
#define __MAIN_H

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "esp_timer.h"
#include "freertos/queue.h"



#define DEBUG_LED_PIN GPIO_NUM_2
#define CAMERA_LED_PIN GPIO_NUM_17
#define BUTTON_INPUT_PIN GPIO_NUM_21
#define SCREEN_DISPLAY_OUTPUT_PIN   GPIO_NUM_15

#define TIMER_FREQ      1000 //1 kHz

#define MESSAGE_QUEUE_SIZE 10

#define HZ_TO_US(hz) (1000000ULL / (hz))

typedef enum
{
    ONE_HZ = HZ_TO_US(TIMER_FREQ * 1),
    TWO_HZ = HZ_TO_US(TIMER_FREQ * 2),
    FOUR_HZ = HZ_TO_US(TIMER_FREQ * 4),
} timer_modulus_t;



extern gpio_config_t debug_led_config;
extern gpio_config_t camera_led_config;
extern gpio_config_t button_input_config;
extern gpio_config_t encoder_config;

#endif