#include "main.h"

static const char* TAG = "IFUSI Project";

void debugLedTask(void* pvParameter);


volatile bool button_pressed = false;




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



static void IRAM_ATTR button_isr_handler(void *arg)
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


void setup()
{
    message_queue = xQueueCreate(MESSAGE_QUEUE_SIZE, sizeof(uint16_t));
    if (message_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create message queue");
    }

    configure_gpio_pins();
  
    blink_modulus = LED_INTERVALS[current_interval_idx];
    configure_ifusi_timer();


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

    xTaskCreate(debugLedTask, "Debug LED", 1024, NULL, tskIDLE_PRIORITY+1, NULL);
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
