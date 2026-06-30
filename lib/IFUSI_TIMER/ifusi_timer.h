#ifndef __IFUSI_TIMER_H
#define __IFUSI_TIMER_H

#include "esp_timer.h"
#include "ifusi_error.h"
#include "ifusi_gpio.h"

#define TIMER_FREQ      1000 //1 kHz

#define HZ_TO_US(hz) (1000000ULL / (hz))

typedef enum
{
    INTERVAL_500MS  = 500,  // 1 Hz (500ms on, 500ms off)
    INTERVAL_250MS  = 250,  // 2 Hz (250ms on, 250ms off)
    INTERVAL_200MS  = 200,
    INTERVAL_125MS  = 125,  // 4 Hz (125ms on, 125ms off)
    INTERVAL_50MS   = 50,   // 20 Hz
    INTERVAL_45MS   = 45,   // 22.2 Hz
    INTERVAL_40MS   = 40,   // 25 Hz
    INTERVAL_35MS   = 35,   // 28.57 Hz
    INTERVAL_20MS  = 20     // 25 Hz (20ms on, 20ms off)

} timer_interval_t;


extern volatile uint64_t TimerCounter;
extern volatile bool toggle_display;
extern volatile uint16_t blink_modulus;


void IRAM_ATTR timerCallback(void* arg);
void configure_ifusi_timer(void);

#endif