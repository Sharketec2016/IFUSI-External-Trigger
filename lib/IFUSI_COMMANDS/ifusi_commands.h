#ifndef __IFUSI_UART_CMDS_H
#define __IFUSI_UART_CMDS_H


extern bool trigger_cameras;

void turn_trigger_off(void);
void turn_trigger_on(void);
void change_blink_modulus(uint16_t val);




#endif //__IFUSI_UART_CMDS_H