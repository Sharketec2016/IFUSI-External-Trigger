//
// Created by matt on 9/14/26.
//

#include "ifusi_tasks.h"
#include "ifusi_uart.h"
#include "ifusi_gpio.h"
#include "ifusi_error.h"
#include "ifusi_commands.h"

#ifdef IFUSI_WIRELESS
#include "ifusi_wireless.h"
#endif
static const char* TAG_RTOS_TASKS = "ifusi_rtos_tasks";
static TaskHandle_t trigger_task_handle = NULL;


static void uart_event_task(void *pvParameters);
static void init_trigger_cameras_task(void);
static void init_uart_task(void);

#ifdef IFUSI_DEBUG
/**
 * @brief Task to blink the debug LED on the dev board at 2 Hz.
 *
 * This task toggles the state of the debug LED every 1000 ms, and is used to indicate that the RTOS is running.
 *
 * @param pvParameter
 */
static void debugLedTask(void* pvParameter);
static void init_debugLedTask(void);
#endif

#ifdef IFUSI_WIRELESS
/**
 * @brief Task to broadcast data over ESP-NOW.
 *
 * This task broadcasts data over ESP-NOW every 1000 ms, and is used to indicate that the RTOS is running.
 *
 * @param pvParameter
 */
static void broadcastTask(void *pvParameters);
static void init_broadcastTask(void);
#endif //IFUSI_WIRELESS



void uart_event_task(void *pvParameters) {

    ESP_LOGI(TAG_RTOS_TASKS, "UART event task started. Waiting for UART events...");
    for(;;) {
        uartProcessEvent();
    }
    ESP_LOGI(TAG_RTOS_TASKS, "UART event task exiting...");
    uartFreeBuffer();
    vTaskDelete(NULL);
}

void trigger_cameras_task(void *pvParameters)
{
    ESP_LOGI(TAG_RTOS_TASKS, "Starting Camera Trigger Task");
    while(1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);


        setTriggerPinLow();
        vTaskDelay(pdMS_TO_TICKS(100));
        setTriggerPinHigh();
        vTaskDelay(pdMS_TO_TICKS(100));
        setTriggerPinLow();

        
        ulTaskNotifyValueClear(NULL, UINT32_MAX);

    }
}

void init_trigger_cameras_task(void)
{
    xTaskCreate(trigger_cameras_task, "Camera Trigger Task", 2048, NULL, tskIDLE_PRIORITY+3, &trigger_task_handle);
}

void init_uart_task(void)
{
    xTaskCreate(uart_event_task, "UART TASK", 4096, NULL, tskIDLE_PRIORITY+2, NULL);
}

void request_camera_trigger(void)
{
    if (trigger_task_handle != NULL){
        xTaskNotifyGive(trigger_task_handle);
    }
}


#ifdef IFUSI_WIRELESS
void broadcastTask(void *pvParameters)
{
    ESP_LOGI(TAG_RTOS_TASKS, "Broadcast task started. Broadcasting data every 1000 ms...");
    while(1)
    {
        if (wireless_state == WIRELESS_STATE_BROADCASTING)
        {
            transmit_broadcast();
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
        else if (wireless_state != WIRELESS_STATE_BROADCASTING && wireless_state != WIRELESS_STATE_UNDEFINED)
        {
            ESP_LOGI(TAG_RTOS_TASKS, "Wireless state is not broadcasting. Current state: %d. Suspending broadcast task.", wireless_state);
            break; // Exit the loop after suspending the task
        }
        else if (wireless_state == WIRELESS_STATE_UNDEFINED)
        {
            break;
        }
    }
    ESP_LOGI(TAG_RTOS_TASKS, "Deleting broadcastTask");
    vTaskDelete(NULL);
    return;
}

void init_broadcastTask(void)
{
    if (wireless_role == WIRELESS_ROLE_COMPUTER)
    {
        xTaskCreate(broadcastTask, "Broadcast Task", 4096, NULL, tskIDLE_PRIORITY+1, NULL);
    }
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

void init_debugLedTask(void)
{
    xTaskCreate(debugLedTask, "Debug LED", 1024, NULL, tskIDLE_PRIORITY+1, NULL);
}
#endif //IFUSI_DEBUG


void init_rtos_tasks(void)
{
    init_uart_task();
    init_trigger_cameras_task();

    #ifdef IFUSI_WIRELESS
    init_broadcastTask();
    #endif

    #ifdef IFUSI_DEBUG
    init_debugLedTask();
    #endif
}