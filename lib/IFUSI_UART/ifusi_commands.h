#ifndef __IFUSI_UART_CMDS_H
#define __IFUSI_UART_CMDS_H

#include "driver/uart.h"
#include "ifusi_error.h"

#define UART_PORT            UART_NUM_0
#define PATTERN_CHR_NUM     (1)
#define UART_BUF_SIZE       (1024)
#define RD_BUF_SIZE         (BUF_SIZE)


void process_serial_line(const char* dtmp);
void print_uart_help_menu(void);
void trigger_cameras(void);




#endif //__IFUSI_UART_CMDS_H