#ifndef __IFUSI_TIMER_H
#define __IFUSI_TIMER_H

#include "esp_timer.h"
#include "ifusi_error.h"
#include "ifusi_gpio.h"

#define TIMER_FREQ      1000 //1 kHz

#define HZ_TO_US(hz) (1000000ULL / (hz))




extern volatile uint64_t TimerCounter;
extern volatile bool toggle_display;
extern volatile uint16_t blink_modulus;


void timerCallback(void* arg);
void configure_ifusi_timer(void);

#endif