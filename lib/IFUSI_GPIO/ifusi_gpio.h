#ifndef __IFUSI_GPIO_H
#define __IFUSI_GPIO_H
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "ifusi_error.h"


#define DEBUG_LED_PIN GPIO_NUM_2
#define CAMERA_TRIGGER_PIN GPIO_NUM_26
#define PHASE_LED_PIN GPIO_NUM_27


extern volatile uint64_t lastIsrTime;
extern QueueHandle_t message_queue;


extern gpio_config_t debug_led_config;
extern gpio_config_t camera_trigger_config;
extern gpio_config_t phase_led_config;
extern gpio_config_t button_input_config;
extern gpio_config_t encoder_config;

void configure_gpio_pins(void);
void button_isr_handler(void *arg);




#endif