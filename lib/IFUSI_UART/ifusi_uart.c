
#include "ifusi_uart.h"

static const char* TAG = "IFUSI_UART";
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

    // Install driver and get the event queue
    uart_driver_install(UART_NUM, UART_BUF_SIZE * 2, UART_BUF_SIZE * 2, 20, &uart0_queue, 0);
    uart_param_config(UART_NUM, &uart_config);

    // Set up the pattern detection for '\n' (Newline)
    uart_enable_pattern_det_baud_intr(UART_NUM, '\n', PATTERN_CHR_NUM, 9, 0, 0);
    
    // Reset the pattern queue length
    uart_pattern_queue_reset(UART_NUM, 20);
}