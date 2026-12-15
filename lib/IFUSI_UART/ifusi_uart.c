
#include <stdint.h>
#include "driver/uart.h"

#include "ifusi_uart.h"
#include "ifusi_commands.h"
#include "ifusi_timer.h"
#include "ifusi_tasks.h"
#ifdef IFUSI_WIRELESS
#include "ifusi_wireless.h"
#endif

#define UART_PORT            UART_NUM_0
#define PATTERN_CHR_NUM     (1)
#define UART_BUF_SIZE       (1024)


static const char* TAG_UART = "ifusi_uart";
QueueHandle_t uart0_queue;

uint8_t* uart_buff = NULL;
static size_t line_pos = 0;
static void print_uart_help_menu(void);
static void process_serial_line(const char* dtmp);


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
    uart_driver_install(UART_PORT, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart0_queue, 0);
    uart_param_config(UART_PORT, &uart_config);

    // Set up the pattern detection for '\r' (Newline)
    // uart_enable_pattern_det_baud_intr(UART_PORT, '\r', PATTERN_CHR_NUM, 9, 0, 0);
    
    // Reset the pattern queue length
    // uart_pattern_queue_reset(UART_PORT, 20);

    uart_buff = (uint8_t*) malloc(UART_BUF_SIZE);

    print_uart_help_menu();

}

void uartProcessEvent(void)
{
    uart_event_t event;
// Wait for a UART event to happen
    if(xQueueReceive(uart0_queue, (void * )&event, (TickType_t)portMAX_DELAY)) {
        switch(event.type) {
            case UART_DATA:
                // we are going to read off 64 byte chunks from the uart fifo
                uint8_t rx_chunk[64];
                size_t buffered_data_len = (event.size < sizeof(rx_chunk)) ? event.size : sizeof(rx_chunk);

                int len = uart_read_bytes(UART_PORT, rx_chunk, buffered_data_len, 100/portTICK_PERIOD_MS);

                for (int i=0; i<len; i++)
                {
                    uint8_t ch = rx_chunk[i];

                    if (ch == '\r' || ch == '\n')
                    {
                        uart_write_bytes(UART_PORT, "\r\n", 2);

                        if (line_pos > 0)
                        {
                            //We need to check and see if we have some valid data to parse. 
                            uart_buff[line_pos] = '\0';
                            process_serial_line((char*)uart_buff);
                            line_pos = 0;
                        }
                    }
                    else if (ch == '\b' || ch == 0x7F)
                    {
                        if (line_pos > 0)
                        {
                            line_pos--;
                            uart_write_bytes(UART_PORT, "\b \b", 3);
                        }
                    }
                    else if (line_pos < UART_BUF_SIZE - 1)
                    {
                        //As we receive the bytes one at a time, we fill out buffer and then echo them back
                        uart_buff[line_pos++] = ch;
                        uart_write_bytes(UART_PORT, (const char*)&ch, 1);
                    }
                }
                break;

            // Optional: Handle other events like buffer overflows
            case UART_FIFO_OVF:
                ESP_LOGW(TAG_UART, "FIFO Overflow");
                uart_flush_input(UART_PORT);
                xQueueReset(uart0_queue);
                line_pos = 0;   //start at the beginning
                break;

            default:
                break;
        }
    }
}

void uartFreeBuffer(void)
{
    if (uart_buff != NULL) {
        free(uart_buff);
        uart_buff = NULL;
    }
}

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

static void uart_print_error(void)
{
    const char* error_msg = "\r\n--- IFUSI UART ERROR ---\r\n"
                            "Invalid command received. Please refer to the help menu.\r\n"
                            "Type 'help' to see the available commands.\r\n"
                            "------------------------\r\n\n";
    uart_write_bytes(UART_PORT, error_msg, strlen(error_msg));
}

static void print_uart_help_menu(void) {
    const char* help_msg = "\r\n--- IFUSI UART HELP MENU ---\r\n"
                           "1. Enter a number (e.g., 50) to set the blink internal in ms for phase LED. (Upper limit is 1000 ms, lower limit is 1 ms).\r\n"
                           "2. Type either on (ON) or off (OFF) to control the phase LED.\r\n"
                           "3. Type 'trigger' to trigger the cameras for 100 ms.\r\n"
                           "4. Type 'curr_rate' to print the current blink rate for phase LED\r\n"
                           "5. Type 'esp_now_status' to see the status of ESP_NOW (assuming wireless module was build in)\r\n"
                           "5. Type 'help' to see this menu again.\r\n"
                           "----------------------------\r\n\n";
    uart_write_bytes(UART_PORT, help_msg, strlen(help_msg));
}

static void mac_to_string(const uint8_t *mac, char* macStr, size_t size)
{
    snprintf(macStr, size, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
}


static void print_esp_now_status(void)
{
    #ifdef IFUSI_WIRELESS
    //grab the current peer list, and whether they are connected.

    char msg[600];
    int len = 0;

    uint8_t macList[ESP_NOW_MAX_NUM_PEERS][6];
    uint8_t peerCount = esp_now_peer_list(macList, 6);

    uint8_t myMac[6];
    char macStr[18];

    
    esp_modules_mac(myMac);


    len += snprintf(msg+len, 600, "\r\n--- ESP NOW Status ---\r\n");
    
    if (len < (int)sizeof(msg))
    {
        mac_to_string(myMac, macStr, sizeof(macStr));
        len += snprintf(msg+len, 600-len, "Esp modules MAC: %s\r\n", macStr);
    }

    if (len < (int)sizeof(msg))
    {
        len += snprintf(msg+len, 600-len, "Wireless State: %s\r\nWireless Role: %s\n\r\n--- Peers ---\n\r", WIRELESS_STATE_STR(wireless_state), WIRELESS_ROLE_STR(wireless_role));
    }

    for (uint8_t i=0; i<peerCount; i++)
    {
        mac_to_string(macList[i], macStr, sizeof(macStr));
        if (len < (int)sizeof(msg))
            len += snprintf(msg+len, 600-len, "Peer: %s\r\n", macStr);
    }

    if (len < (int)sizeof(msg))
        len += snprintf(msg+len, 600-len, "\r\n");
    #else
    const char* msg = "\r\n\r\nESP NOW is not configured for this module. Wireless capability is disabled.\r\n\n\n";
    #endif

    uart_write_bytes(UART_PORT, msg, strlen(msg));
    print_uart_help_menu();

}

static void process_serial_line(const char* dtmp)
{

    if(dtmp == NULL || strlen(dtmp) == 0) {
        #ifdef IFUSI_DEBUG
        ESP_LOGE(TAG_UART, "Received empty command");
        #endif
        uart_print_error();
        return;
    }

    // Check for specific command "retry esp_now"
    // Note: strstr is used to find the substring in case there are leading/trailing whitespaces or newlines
    if(strstr(dtmp, "curr_rate") != NULL)
    {
        print_current_blink_rate();
    }
    else if (strstr(dtmp, "esp_now_status"))
    {
        print_esp_now_status();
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
        #ifdef IFUSI_WIRELESS
        if (wireless_role == WIRELESS_ROLE_TRIGGER)
        {
            request_camera_trigger();
        }
        else if (wireless_role == WIRELESS_ROLE_COMPUTER)
        {
            transmit_trigger();
        }
        #else

        request_camera_trigger();
        
        #endif

    }
    else
    {
        // Extract float from message
        char *endptr;
        float val = strtof(dtmp, &endptr);

        if (dtmp == endptr)
        {
            #ifdef IFUSI_DEBUG
            ESP_LOGW(TAG_UART, "No numeric value found in message");
            #endif
        }
        else
        {
            ESP_LOGI(TAG_UART, "Extracted float: %.2f", val);
            change_blink_modulus((uint16_t)val);
        }
        
    }
}




