#include "main.h"

static const char* TAG = "IFUSI Project";

void setup()
{
    message_queue = xQueueCreate(MESSAGE_QUEUE_SIZE, sizeof(uint16_t));
    if (message_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create message queue");
    }

    configure_gpio_pins();
  
    // Initialize blink_modulus to the first interval
    // blink_modulus = 500; 
    // configure_ifusi_timer();


    // gpio_install_isr_service(0);
    // gpio_isr_handler_add(BUTTON_INPUT_PIN, button_isr_handler, NULL);

    // nvs_init();
    // wifi_init();
    // init_esp_now();

    // register_proper_macaddress();

    init_uart();
    print_uart_help_menu();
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


static void uart_event_task(void *pvParameters) {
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
                        ESP_LOGI(TAG, "Whole message received: %s", (char*)dtmp);


                        
                        // Check for specific command "retry esp_now"
                        // Note: strstr is used to find the substring in case there are leading/trailing whitespaces or newlines
                        if (strstr((char*)dtmp, "retry esp_now") != NULL) {
                            ESP_LOGI(TAG, "Command 'retry esp_now' detected. Re-registering MAC address...");
                            register_proper_macaddress();
                        } 
                        else if(strstr((char*)dtmp, "curr_rate") != NULL)
                        {
                            print_current_blink_rate();
                        }
                        else if (strstr((char*)dtmp, "help") != NULL) {
                            print_uart_help_menu();
                        }
                        else if( (strstr((char*)dtmp, "ON") != NULL) || (strstr((char*)dtmp, "on") != NULL) )
                        {
                            gpio_set_level(CAMERA_LED_PIN, 1);
                        }
                        else if( (strstr((char*)dtmp, "OFF") != NULL) || (strstr((char*)dtmp, "off") != NULL) )
                        {
                            gpio_set_level(CAMERA_LED_PIN, 0);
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
                            ESP_LOGW(TAG, "No numeric value found in message");
                        } else {
                            ESP_LOGI(TAG, "Extracted float: %.2f", val);
                            
                            // You can now use 'val' as needed, e.g., update blink_modulus
                            blink_modulus = (uint16_t)val; 
                            xQueueSend(message_queue, &blink_modulus, 0);

                        }
                    }
                    break;
                }
                
                // Optional: Handle other events like buffer overflows
                case UART_FIFO_OVF:
                    ESP_LOGW(TAG, "FIFO Overflow");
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


void app_main() 
{
    setup();

    xTaskCreate(debugLedTask, "Debug LED", 1024, NULL, tskIDLE_PRIORITY+1, NULL);
    // xTaskCreate(sendButtonPress, "Send Button Press", 2048, NULL, tskIDLE_PRIORITY+1, NULL);
    xTaskCreate(uart_event_task, "UART TASK", 4096, NULL, tskIDLE_PRIORITY+2, NULL);
    static uint16_t msg = 0x00;
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    
}
