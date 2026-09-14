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

void app_main() 
{
    setup();

    #ifdef IFUSI_DEBUG
    xTaskCreate(debugLedTask, "Debug LED", 1024, NULL, tskIDLE_PRIORITY+1, NULL);
    #endif
    
    #ifdef IFUSI_WIRELESS
    xTaskCreate(buttonPressTask, "Send Button Press", 2048, NULL, tskIDLE_PRIORITY+1, NULL);
    #endif
    
    
    xTaskCreate(uart_event_task, "UART TASK", 4096, NULL, tskIDLE_PRIORITY+2, NULL);


    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
        taskYIELD();
    }
    
}
