#include "main.h"

static const char* TAG = "IFUSI Project";

void setup()
{
    message_queue = xQueueCreate(MESSAGE_QUEUE_SIZE, sizeof(uint16_t));
    if (message_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create message queue");
    }

    configure_gpio_pins();
  
#ifdef IFUSI_PHASE_DEBUG
    configure_ifusi_timer();
#endif //IFUSI_PHASE_DEBUG

#ifdef IFUSI_WIRELESS
    ifusi_wireless_init();
#endif


    init_uart();
    print_uart_help_menu();
}


#ifdef IFUSI_DEBUG
/**
 * @brief Task to blink the debug LED on the dev board at 2 Hz.
 * 
 * This task toggles the state of the debug LED every 1000 ms, and is used to indicate that the RTOS is running.
 * 
 * @param pvParameter 
 */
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
#endif //IFUSI_DEBUG



#ifdef IFUSI_WIRELESS
void sendButtonPress(void* pvParameter)
{
    static uint16_t msg = 0x00;
    while(1)
    {
        if(message_queue != NULL && xQueueReceive(message_queue, &msg, 0) == pdTRUE)
        {
            ESP_LOGI(TAG, "Button Pressed: %d. Sending message", msg);
    
            transmit_esp_now_data(msg);
        }      
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
#endif //IFUSI_WIRELESS




void app_main() 
{
    setup();

    #ifdef IFUSI_DEBUG
    xTaskCreate(debugLedTask, "Debug LED", 1024, NULL, tskIDLE_PRIORITY+1, NULL);
    #endif
    
    #ifdef IFUSI_WIRELESS
    xTaskCreate(sendButtonPress, "Send Button Press", 2048, NULL, tskIDLE_PRIORITY+1, NULL);
    #endif
    
    
    xTaskCreate(uart_event_task, "UART TASK", 4096, NULL, tskIDLE_PRIORITY+2, NULL);


    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
        taskYIELD();
    }
    
}
