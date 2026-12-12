#include "driver/gpio.h"
#include "esp_err.h"
#include "ifusi_error.h"
#include "ifusi_gpio.h"


const char *gpio_tag = "ifusi_gpio";

#define DEBUG_LED_PIN       GPIO_NUM_2
#define CAMERA_TRIGGER_PIN  GPIO_NUM_26
#define PHASE_LED_PIN       GPIO_NUM_27
#define ROLE_SELECT_PIN     GPIO_NUM_4

// GPIO configurations

gpio_config_t camera_trigger_config = {
    .pin_bit_mask = (1ULL << CAMERA_TRIGGER_PIN),
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
};

#ifdef IFUSI_WIRELESS

gpio_config_t wireless_role_select = {
    .pin_bit_mask = (1ULL << ROLE_SELECT_PIN),
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_ENABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
};

#endif //IFUSI_WIRELESS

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
#endif //IFUSI_PHASE_DEBUG




//-----------------------------------------------------------------------

void configure_gpio_pins(void)
{
    // Configure LEDs
    #ifdef IFUSI_WIRELESS
    ESP_ERROR_CHECK(gpio_config(&wireless_role_select));
    #endif //IFUSI_WIRELESS

    #ifdef IFUSI_DEBUG
    ESP_ERROR_CHECK(gpio_config(&debug_led_config));
    #endif //IFUSI_DEBUG

    #ifdef IFUSI_PHASE_DEBUG
    ESP_ERROR_CHECK(gpio_config(&phase_led_config));
    #endif //IFUSI_PHASE_DEBUG

    ESP_ERROR_CHECK(gpio_config(&camera_trigger_config));
}

void toggleDebugLed(void)
{
    #ifdef IFUSI_DEBUG
    static uint8_t toggle = 0x00;
    gpio_set_level(DEBUG_LED_PIN, toggle);
    toggle ^= 1;
    #endif //IFUSI_DEBUG
}

void setTriggerPinHigh(void)
{
    gpio_set_level(CAMERA_TRIGGER_PIN, 1);
}

void setTriggerPinLow(void)
{
    gpio_set_level(CAMERA_TRIGGER_PIN, 0);
}

void setPhaseLedHigh(void)
{
    #ifdef IFUSI_PHASE_DEBUG
    gpio_set_level(PHASE_LED_PIN, 1);
    #endif //IFUSI_PHASE_DEBUG
}

void setPhaseLedLow(void)
{
    #ifdef IFUSI_PHASE_DEBUG
    gpio_set_level(PHASE_LED_PIN, 0);
    #endif //IFUSI_PHASE_DEBUG
}

int getWirelessRoleSelectPinLevel(void)
{
    #ifdef IFUSI_WIRELESS
    return gpio_get_level(ROLE_SELECT_PIN);
    #else
    return -1; // Return -1 if IFUSI_WIRELESS is not defined
    #endif //IFUSI_WIRELESS
}