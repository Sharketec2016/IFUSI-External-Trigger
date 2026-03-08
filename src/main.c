#include "main.h"

static const char* TAG = "IFUSI Project";

void debugLedTask(void* pvParameter);
void IRAM_ATTR timerCallback(void* arg);


// Initial delay in milliseconds (half period)
// 500ms delay = 1Hz frequency (1000ms total period)
volatile uint32_t led_delay = 500; 
volatile bool toggle_display = false;
volatile bool button_pressed = false;

uint64_t Count = 0x00;

timer_interval_t interval_ms = INTERVAL_500MS;

QueueHandle_t message_queue;
esp_timer_handle_t timer_handle = NULL;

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



esp_timer_create_args_t timer_config = {
    .arg = NULL,
    .callback = timerCallback,
    .name = "LED TIMER",
    .skip_unhandled_events = true
};


void IRAM_ATTR timerCallback(void* arg)
{
    Count++;
    if((Count % interval_ms) == 0)
    {
        gpio_set_level(CAMERA_LED_PIN, toggle_display);
        toggle_display = !toggle_display;
    }    
}




static void IRAM_ATTR button_isr_handler(void *arg)
{
    // Cyclic nature of the push button using a lookup table
    uint64_t curr_time = Count;

    if((curr_time - lastIsrTime) > 200) // 200ms debounce
    {
        lastIsrTime = curr_time;
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        
        // Increment index with wrap-around
        current_interval_idx = (current_interval_idx + 1) % NUM_INTERVALS;
        
        // Update the active interval
        interval_ms = (timer_interval_t)LED_INTERVALS[current_interval_idx];
        
        uint16_t val = LED_INTERVALS[current_interval_idx];

        if (message_queue != NULL) {
            xQueueSendFromISR(message_queue, &val, &xHigherPriorityTaskWoken);
        }

        if(xHigherPriorityTaskWoken)
        {
            portYIELD_FROM_ISR();
        }
    }
}


void setup()
{
    message_queue = xQueueCreate(MESSAGE_QUEUE_SIZE, sizeof(uint16_t));
    if (message_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create message queue");
    }

    // Configure LEDs
    ESP_ERROR_CHECK(gpio_config(&debug_led_config));
    ESP_ERROR_CHECK(gpio_config(&camera_led_config));
    ESP_ERROR_CHECK(gpio_config(&button_input_config));
  
    ESP_ERROR_CHECK(esp_timer_create(&timer_config, &timer_handle));
    esp_timer_start_periodic(timer_handle, HZ_TO_US(TIMER_FREQ));


    gpio_install_isr_service(0);
    gpio_isr_handler_add(BUTTON_INPUT_PIN, button_isr_handler, NULL);
}

void debugLedTask(void* pvParameter)
{
    static uint8_t toggle = 0x00;
    while(1)
    {
        gpio_set_level(DEBUG_LED_PIN, toggle);
        toggle ^= 1;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}    

void app_main() 
{
    setup();

    // xTaskCreate(debugLedTask, "Debug LED", 1024, NULL, tskIDLE_PRIORITY+1, NULL);
    static uint16_t msg = 0x00;
    while(1)
    {
        if(message_queue != NULL && xQueueReceive(message_queue, &msg, 0) == pdTRUE)
        {
            ESP_LOGI(TAG, "LED Toggle interval changed to: %d ms", msg);
        }      
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    
}
