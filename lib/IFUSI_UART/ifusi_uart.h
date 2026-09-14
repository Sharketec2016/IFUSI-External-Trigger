#ifndef __IFUSI_UART_H
#define __IFUSI_UART_H

#include <stdint.h>



void init_uart(void);
void uartProcessEvent(void);
void print_uart_help_menu(void);
void uartFreeBuffer(void);

#endif