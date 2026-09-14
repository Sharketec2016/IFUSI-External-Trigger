
#include "ifusi_uart.h"

static const char* TAG_UART = "IFUSI_UART";
QueueHandle_t uart0_queue;

QueueHandle_t message_queue;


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
    uart_enable_pattern_det_baud_intr(UART_PORT, '\r', PATTERN_CHR_NUM, 9, 0, 0);
    
    // Reset the pattern queue length
    uart_pattern_queue_reset(UART_PORT, 20);
}






