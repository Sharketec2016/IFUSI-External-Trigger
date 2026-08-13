#include "ifusi_gpio.h"

// GPIO configurations

#ifdef IFUSI_DEBUG
gpio_config_t debug_led_config = {
    .pin_bit_mask = (1ULL << DEBUG_LED_PIN),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
};
#endif //IFUSI_DEBUG

#ifdef IFUSI_PHASE_DEBUG

gpio_config_t phase_led_config = {
    .pin_bit_mask = (1ULL << PHASE_LED_PIN),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
};
#endif


gpio_config_t camera_trigger_config = {
    .pin_bit_mask = (1ULL << CAMERA_TRIGGER_PIN),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
};

//-----------------------------------------------------------------------



void configure_gpio_pins(void)
{
    // Configure LEDs
    #ifdef IFUSI_DEBUG
    ESP_ERROR_CHECK(gpio_config(&debug_led_config));
    #endif //IFUSI_DEBUG


    #ifdef IFUSI_PHASE_DEBUG
    ESP_ERROR_CHECK(gpio_config(&phase_led_config));
    #endif //IFUSI_PHASE_DEBUG

    ESP_ERROR_CHECK(gpio_config(&camera_trigger_config));

}
