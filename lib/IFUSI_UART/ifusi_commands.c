#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ifusi_commands.h"
#include "ifusi_uart.h"
#include "ifusi_gpio.h"
#include "ifusi_timer.h"

#ifdef IFUSI_WIRELESS
#include "ifusi_wireless.h"
#endif


static const char* TAG_UART_CMDS = "IFUSI_UART";


static void print_current_blink_rate(void)
{
    char buf[128];
    int len = snprintf(buf, sizeof(buf), 
                        "\r\n\n--- IFUSI Settings ---\r\n"
                        "Current Blink Rate: %u\r\n\n",
                        blink_modulus);
    if(len >= sizeof(buf))
    {
        len = sizeof(buf) - 1;
    }
    uart_write_bytes(UART_PORT, buf, len);

}

static void change_blink_modulus(const char* dtmp)
{
    // Extract float from message
    char *endptr;
    float val = strtof(dtmp, &endptr);
    
    if (dtmp == endptr) {
        #ifdef IFUSI_DEBUG
        ESP_LOGW(TAG_UART_CMDS, "No numeric value found in message");
        #endif
    } else {
        ESP_LOGI(TAG_UART_CMDS, "Extracted float: %.2f", val);
        
        // You can now use 'val' as needed, e.g., update blink_modulus
        blink_modulus = (uint16_t)val; 
    }
}

static void uart_print_error(void)
{
    const char* error_msg = "\r\n--- IFUSI UART ERROR ---\r\n"
                            "Invalid command received. Please refer to the help menu.\r\n"
                            "Type 'help' to see the available commands.\r\n"
                            "------------------------\r\n\n";
    uart_write_bytes(UART_PORT, error_msg, strlen(error_msg));
}

static void turn_trigger_on(void)
{
    setTriggerPinHigh();
}

static void turn_trigger_off(void)
{
    setTriggerPinLow();
}

static void trigger_cameras(void)
{
    setTriggerPinLow();
    vTaskDelay(pdMS_TO_TICKS(100));
    setTriggerPinHigh();
    vTaskDelay(pdMS_TO_TICKS(100));
    setTriggerPinLow();
}


void print_uart_help_menu(void) {
    const char* help_msg = "\r\n--- IFUSI UART HELP MENU ---\r\n"
                           "1. Enter a number (e.g., 50.5) to set the blink ON internal in ms (Upper limit is 1000 ms, lower limit is 1 ms).\r\n"
                           "2. Type either on (ON) or off (OFF) to control the camera LED.\r\n"
                           "3. Type 'trigger' to trigger the camera LED for 100 ms.\r\n"
                           "4. Type 'retry esp_now' to re-initialize peer discovery.\r\n"
                           "5. Type 'curr_rate' to print the current blink rate\r\n"
                           "6. Type 'help' to see this menu again.\r\n"
                           "----------------------------\r\n\n";
    uart_write_bytes(UART_PORT, help_msg, strlen(help_msg));
}


void process_serial_line(const char* dtmp)
{

    if(dtmp == NULL || strlen(dtmp) == 0) {
        #ifdef IFUSI_DEBUG
        ESP_LOGE(TAG_UART_CMDS, "Received empty command");
        #endif
        uart_print_error();
        return;
    }

// Check for specific command "retry esp_now"
    // Note: strstr is used to find the substring in case there are leading/trailing whitespaces or newlines
    if (strstr(dtmp, "retry esp_now") != NULL) 
    {
        #ifdef IFUSI_WIRELESS
        ESP_LOGI(TAG_UART_CMDS, "Command 'retry esp_now' detected. Re-registering MAC address...");
        register_proper_macaddress();
        #else
        ESP_LOGW(TAG_UART_CMDS, "Wireless functionality is not enabled. Cannot retry esp_now.");
        #endif
    } 
    else if(strstr(dtmp, "curr_rate") != NULL)
    {
        print_current_blink_rate();
    }
    else if (strstr(dtmp, "help") != NULL) 
    {
        print_uart_help_menu();
    }
    else if((strstr((char*)dtmp, "ON") != NULL) || (strstr((char*)dtmp, "on") != NULL) )
    {
        turn_trigger_on();
    }
    else if((strstr((char*)dtmp, "OFF") != NULL) || (strstr((char*)dtmp, "off") != NULL) )
    {
        turn_trigger_off();
    }
    else if(strstr((char*)dtmp, "trigger") != NULL)
    {
        trigger_cameras();
    }
    else
    {
        change_blink_modulus(dtmp);
    }
}



