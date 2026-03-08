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

timer_modulus_t modulus = ONE_HZ;




QueueHandle_t message_queue;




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



void IRAM_ATTR timerCallback(void* arg)
{
    Count++;
    if((Count % modulus) == 0)
    {
        gpio_set_level(CAMERA_LED_PIN, toggle_display);
        toggle_display = !toggle_display;
    }    
}

static void IRAM_ATTR button_isr_handler(void *arg)
{
    //Cyclic nature of the push button. We cycle between the desired frequencies. 
    switch(modulus)
    {
        case ONE_HZ:
            modulus = TWO_HZ;
        break;

        case TWO_HZ:
            modulus = FOUR_HZ;
        break;

        case FOUR_HZ:
            modulus = ONE_HZ;
        break;
    }
}


void setup()
{

    esp_timer_create_args_t timer_config = {
        .arg = NULL,
        .callback = timerCallback,
        .name = "LED TIMER",
        .skip_unhandled_events = true
    };

    esp_timer_handle_t timer_handle = NULL;

    message_queue = xQueueCreate(MESSAGE_QUEUE_SIZE, sizeof(uint8_t));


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
    static uint8_t msg = 0x00;
    while(1)
    {
        if(xQueueReceive(message_queue, &msg, 0) == pdTRUE)
        {
            ESP_LOGI(TAG, "LED Frequency changed to : %d", msg);
        }      
    }
    
}
