#ifndef __IFUSI_GPIO_H
#define __IFUSI_GPIO_H
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "ifusi_error.h"
#include "ifusi_timer.h"

#define DEBUG_LED_PIN GPIO_NUM_2
#define CAMERA_LED_PIN GPIO_NUM_26
#define BUTTON_INPUT_PIN GPIO_NUM_25
#define SCREEN_DISPLAY_OUTPUT_PIN   GPIO_NUM_15


#define LED_BLINK_INTERVALS \
    X(INTERVAL_500MS) \
    X(INTERVAL_250MS) \
    X(INTERVAL_200MS) \
    X(INTERVAL_125MS) \
    X(INTERVAL_50MS)  \
    X(INTERVAL_45MS)  \
    X(INTERVAL_40MS)  \
    X(INTERVAL_35MS)  \
    X(INTERVAL_20MS)    



#define X(name) name,
typedef enum {
    LED_BLINK_INTERVALS
} led_blink_interval_t;
#undef X


extern volatile uint64_t lastIsrTime;
extern QueueHandle_t message_queue;


extern gpio_config_t debug_led_config;
extern gpio_config_t camera_led_config;
extern gpio_config_t button_input_config;
extern gpio_config_t encoder_config;

void configure_gpio_pins(void);
void button_isr_handler(void *arg);




#endif