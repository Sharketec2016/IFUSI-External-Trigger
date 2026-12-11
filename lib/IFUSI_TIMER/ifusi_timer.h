#ifndef __IFUSI_TIMER_H
#define __IFUSI_TIMER_H

#include <stdint.h>

extern volatile uint16_t blink_modulus;


void configure_ifusi_timer(void);

#endif