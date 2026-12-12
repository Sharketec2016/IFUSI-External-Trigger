//
// Created by matt on 9/14/26.
//

#include "app_tasks.h"
#include "ifusi_uart.h"
#include "ifusi_gpio.h"
#include "ifusi_error.h"
#include "ifusi_commands.h"

#ifdef IFUSI_WIRELESS
#include "ifusi_wireless.h"
#endif
static const char* TAG_RTOS_TASKS = "ifusi_rtos_tasks";

void uart_event_task(void *pvParameters) {

    ESP_LOGI(TAG_RTOS_TASKS, "UART event task started. Waiting for UART events...");
    for(;;) {
        uartProcessEvent();
    }
    ESP_LOGI(TAG_RTOS_TASKS, "UART event task exiting...");
    uartFreeBuffer();
    vTaskDelete(NULL);
}



#ifdef IFUSI_WIRELESS
void broadcastTask(void *pvParameters)
{
    ESP_LOGI(TAG_RTOS_TASKS, "Broadcast task started. Broadcasting data every 1000 ms...");
    while(1)
    {
        if (wireless_state == WIRELESS_STATE_BROADCASTING)
        {
            broadcast_station();
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
        else if (wireless_state != WIRELESS_STATE_BROADCASTING && wireless_state != WIRELESS_STATE_UNDEFINED)
        {
            ESP_LOGI(TAG_RTOS_TASKS, "Wireless state is not broadcasting. Current state: %d. Suspending broadcast task.", wireless_state);
            vTaskSuspend(NULL);
            break; // Exit the loop after suspending the task
        }
    }
    ESP_LOGI(TAG_RTOS_TASKS, "Deleting broadcastTask");
    vTaskDelete(NULL);
    return;
}
#endif //IFUSI_WIRELESS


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

