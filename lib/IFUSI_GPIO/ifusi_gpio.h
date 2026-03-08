#ifndef __IFUSI_GPIO_H
#define __IFUSI_GPIO_H
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"

#define DEBUG_LED_PIN GPIO_NUM_2
#define CAMERA_LED_PIN GPIO_NUM_17
#define BUTTON_INPUT_PIN GPIO_NUM_21
#define SCREEN_DISPLAY_OUTPUT_PIN   GPIO_NUM_15




extern gpio_config_t debug_led_config;
extern gpio_config_t camera_led_config;
extern gpio_config_t button_input_config;
extern gpio_config_t encoder_config;

void configure_gpio_pins(void);

#endif