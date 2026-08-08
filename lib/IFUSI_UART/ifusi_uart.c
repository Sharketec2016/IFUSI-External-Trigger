
#include "ifusi_uart.h"

static const char* TAG_UART = "IFUSI_UART";
QueueHandle_t uart0_queue;

void print_uart_help_menu(void) {
    const char* help_msg = "\n--- IFUSI UART HELP MENU ---\n"
                           "1. Enter a number (e.g., 50.5) to set the blink ON internal in ms (Upper limit is 1000 ms, lower limit is 1 ms).\n"
                           "2. Type either on (ON) or off (OFF) to control the camera LED.\n"
                           "3. Type 'trigger' to trigger the camera LED for 100 ms.\n"
                           "4. Type 'retry esp_now' to re-initialize peer discovery.\n"
                           "5. Type 'curr_rate' to print the current blink rate\n"
                           "6. Type 'help' to see this menu again.\n"
                           "----------------------------\n\n";
    uart_write_bytes(UART_NUM, help_msg, strlen(help_msg));
}

void print_current_blink_rate(void)
{
    char buf[128];
    int len = snprintf(buf, sizeof(buf), 
                        "\n\n--- IFUSI Settings ---\n"
                        "Current Blink Rate: %u\n\n",
                        blink_modulus);
    if(len >= sizeof(buf))
    {
        len = sizeof(buf) - 1;
    }
    uart_write_bytes(UART_NUM, buf, len);

}

void init_uart(void) {
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_LOGI(TAG_UART, "Initializing UART with baud rate: %d", uart_config.baud_rate);

    // Install driver and get the event queue
    uart_driver_install(UART_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart0_queue, 0);
    uart_param_config(UART_NUM, &uart_config);

    // Set up the pattern detection for '\n' (Newline)
    uart_enable_pattern_det_baud_intr(UART_NUM, '\n', PATTERN_CHR_NUM, 9, 0, 0);
    
    // Reset the pattern queue length
    uart_pattern_queue_reset(UART_NUM, 20);
}



void uart_event_task(void *pvParameters) {
    uart_event_t event;
    uint8_t* dtmp = (uint8_t*) malloc(UART_BUF_SIZE);
    
    for(;;) {
        // Wait for a UART event to happen
        if(xQueueReceive(uart0_queue, (void * )&event, (TickType_t)portMAX_DELAY)) {
            bzero(dtmp, UART_BUF_SIZE);
            
            switch(event.type) {
                // This event triggers when the '\n' is detected
                case UART_PATTERN_DET: {
                    size_t buffered_size;
                    uart_get_buffered_data_len(UART_NUM, &buffered_size);
                    int pos = uart_pattern_pop_pos(UART_NUM);
                    
                    if (pos != -1) {
                        int read_len = uart_read_bytes(UART_NUM, dtmp, pos + 1, 100 / portTICK_PERIOD_MS);
                        dtmp[read_len] = '\0';
                        ESP_LOGI(TAG_UART, "Whole message received: %s", (char*)dtmp);


                        
                        // Check for specific command "retry esp_now"
                        // Note: strstr is used to find the substring in case there are leading/trailing whitespaces or newlines
                        if (strstr((char*)dtmp, "retry esp_now") != NULL) {
#ifdef IFUSI_WIRELESS
                            ESP_LOGI(TAG_UART, "Command 'retry esp_now' detected. Re-registering MAC address...");
                            register_proper_macaddress();
#else
                            ESP_LOGW(TAG_UART, "Wireless functionality is not enabled. Cannot retry esp_now.");
#endif
                        } 
                        else if( (strstr((char*)dtmp, "ON") != NULL) || (strstr((char*)dtmp, "on") != NULL) )
                        {
                            gpio_set_level(CAMERA_LED_PIN, 1);
                        }
                        else if( (strstr((char*)dtmp, "OFF") != NULL) || (strstr((char*)dtmp, "off") != NULL) )
                        {
                            gpio_set_level(CAMERA_LED_PIN, 0);
                        }

                        else if(strstr((char*)dtmp, "curr_rate") != NULL)
                        {
                            print_current_blink_rate();
                        }
                        else if (strstr((char*)dtmp, "help") != NULL) {
                            print_uart_help_menu();
                        }

                        
                        else if(strstr((char*)dtmp, "trigger") != NULL)
                        {
                            gpio_set_level(CAMERA_LED_PIN, 0);
                            vTaskDelay(pdMS_TO_TICKS(100));
                            gpio_set_level(CAMERA_LED_PIN, 1);
                            vTaskDelay(pdMS_TO_TICKS(100));
                            gpio_set_level(CAMERA_LED_PIN, 0);
                        }



                        // Extract float from message
                        char *endptr;
                        float val = strtof((char*)dtmp, &endptr);
                        
                        if ((char*)dtmp == endptr) {
                            ESP_LOGW(TAG_UART, "No numeric value found in message");
                        } else {
                            ESP_LOGI(TAG_UART, "Extracted float: %.2f", val);
                            
                            // You can now use 'val' as needed, e.g., update blink_modulus
                            blink_modulus = (uint16_t)val; 
                            xQueueSend(message_queue, &blink_modulus, 0);

                        }
                    }
                    break;
                }
                
                // Optional: Handle other events like buffer overflows
                case UART_FIFO_OVF:
                    ESP_LOGW(TAG_UART, "FIFO Overflow");
                    uart_flush_input(UART_NUM);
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



