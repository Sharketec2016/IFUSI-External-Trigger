#include "ifusi_gpio.h"

QueueHandle_t message_queue;

volatile uint64_t lastIsrTime = 0x00; 

static const uint16_t LED_INTERVALS[] = {
    INTERVAL_500MS,
    INTERVAL_250MS,
    INTERVAL_125MS,
    INTERVAL_50MS,
    INTERVAL_45MS,  
    INTERVAL_40MS,  
    INTERVAL_35MS, 
    INTERVAL_20MS
};


#define NUM_INTERVALS (sizeof(LED_INTERVALS) / sizeof(LED_INTERVALS[0]))
static uint8_t current_interval_idx = 0;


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


void IRAM_ATTR button_isr_handler(void *arg)
{
    // Cyclic nature of the push button using a lookup table
    uint64_t curr_time = TimerCounter;

    if((curr_time - lastIsrTime) > 200) // 200ms debounce
    {
        lastIsrTime = curr_time;
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        
        // Increment index with wrap-around
        current_interval_idx = (current_interval_idx + 1) % NUM_INTERVALS;
        
        
        uint16_t val = LED_INTERVALS[current_interval_idx];
        blink_modulus = val;
        
        if (message_queue != NULL) {
            xQueueSendFromISR(message_queue, &val, &xHigherPriorityTaskWoken);
        }

        if(xHigherPriorityTaskWoken)
        {
            portYIELD_FROM_ISR();
        }
    }
}