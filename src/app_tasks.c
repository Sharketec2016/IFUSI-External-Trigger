//
// Created by matt on 9/14/26.
//

#include "app_tasks.h"
#include "ifusi_uart.h"

static const char* TAG_RTOS_TASKS = "IFUSI RTOS TASKS";

void uart_event_task(void *pvParameters) {
    uart_event_t event;
    uint8_t* dtmp = (uint8_t*) malloc(UART_BUF_SIZE);

    for(;;) {
        // Wait for a UART event to happen
        if(xQueueReceive(uart0_queue, (void * )&event, (TickType_t)portMAX_DELAY)) {
            bzero(dtmp, UART_BUF_SIZE);

            switch(event.type) {
                // This event triggers when the '\r' is detected
                case UART_PATTERN_DET: {
                    size_t buffered_size;
                    uart_get_buffered_data_len(UART_PORT, &buffered_size);
                    int pos = uart_pattern_pop_pos(UART_PORT);

                    if (pos != -1) {
                        int read_len = uart_read_bytes(UART_PORT, dtmp, pos + 1, 100 / portTICK_PERIOD_MS);
                        dtmp[read_len] = '\0';

#ifdef IFUSI_DEBUG
                        ESP_LOGD(TAG_RTOS_TASKS, "Whole message received: %s", (char*)dtmp);
#endif


                        process_serial_line((char*)dtmp);
                    }
                    break;
                }

                // Optional: Handle other events like buffer overflows
                case UART_FIFO_OVF:
                    ESP_LOGW(TAG_RTOS_TASKS, "FIFO Overflow");
                    uart_flush_input(UART_PORT);
                    xQueueReset(uart0_queue);
                    break;

                default:
                    break;
            }
        }
    }
    free(dtmp);
    vTaskDelete(NULL);
}





#ifdef IFUSI_DEBUG
void debugLedTask(void* pvParameter)
{
    while(1)
    {
        toggleDebugLed();
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
#endif //IFUSI_DEBUG

#ifdef IFUSI_WIRELESS
void buttonPressTask(void* pvParameter)
{
    static uint16_t msg = 0x00;
    while(1)
    {
        if(message_queue != NULL && xQueueReceive(message_queue, &msg, 0) == pdTRUE)
        {
            ESP_LOGI(TAG_RTOS_TASKS, "Button Pressed: %d. Sending message", msg);

            transmit_esp_now_data(msg);
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
#endif //IFUSI_WIRELESS