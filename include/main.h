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
    INTERVAL_500MS  = 500,  // 1 Hz (500ms on, 500ms off)
    INTERVAL_250MS  = 250,  // 2 Hz (250ms on, 250ms off)
    INTERVAL_125MS  = 125,  // 4 Hz (125ms on, 125ms off)
    INTERVAL_50MS   = 50,   // 20 Hz
    INTERVAL_45MS   = 45,   // 22.2 Hz
    INTERVAL_40MS   = 40,   // 25 Hz
    INTERVAL_35MS   = 35,   // 28.57 Hz
    INTERVAL_20MS  = 20     // 25 Hz (20ms on, 20ms off)

} timer_interval_t;



extern gpio_config_t debug_led_config;
extern gpio_config_t camera_led_config;
extern gpio_config_t button_input_config;
extern gpio_config_t encoder_config;

#endif