//
// Created by matt on 9/14/26.
//

#include "app_tasks.h"
#include "ifusi_uart.h"
#include "ifusi_gpio.h"
#include "ifusi_error.h"

static const char* TAG_RTOS_TASKS = "IFUSI RTOS TASKS";

void uart_event_task(void *pvParameters) {

    ESP_LOGI(TAG_RTOS_TASKS, "UART event task started. Waiting for UART events...");
    for(;;) {
        uartProcessEvent();
    }
    ESP_LOGI(TAG_RTOS_TASKS, "UART event task exiting...");
    uartFreeBuffer();
    vTaskDelete(NULL);
}





#ifdef IFUSI_DEBUG
void debugLedTask(void* pvParameter)
{
    ESP_LOGD(TAG_RTOS_TASKS, "Debug LED task started. Toggling debug LED every 1000 ms...");
    while(1)
    {
        toggleDebugLed();
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
#endif //IFUSI_DEBUG

