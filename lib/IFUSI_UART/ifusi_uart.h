#ifndef __IFUSI_UART_H
#define __IFUSI_UART_H

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "ifusi_error.h"
#include "ifusi_timer.h"


#include "ifusi_commands.h"

#ifdef IFUSI_WIRELESS
#include "ifusi_wireless.h"
#endif




#define UART_PORT            UART_NUM_0
#define PATTERN_CHR_NUM     (1)
#define UART_BUF_SIZE       (1024)
#define RD_BUF_SIZE         (BUF_SIZE)


extern QueueHandle_t uart0_queue;
void init_uart(void);
void uart_event_task(void *pvParameters);


#endif