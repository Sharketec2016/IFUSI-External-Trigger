#include "ifusi_gpio.h"


// GPIO configurations
gpio_config_t debug_led_config = {
    .pin_bit_mask = (1ULL << DEBUG_LED_PIN),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
};

gpio_config_t camera_led_config = {
    .pin_bit_mask = (1ULL << CAMERA_LED_PIN),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
};

gpio_config_t button_input_config = {
    .pin_bit_mask = (1ULL << BUTTON_INPUT_PIN),
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_ENABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_NEGEDGE
};

void configure_gpio_pins(void)
{
    // Configure LEDs
    ESP_ERROR_CHECK(gpio_config(&debug_led_config));
    ESP_ERROR_CHECK(gpio_config(&camera_led_config));
    ESP_ERROR_CHECK(gpio_config(&button_input_config));

    // configure_gpio_interrupts();
}