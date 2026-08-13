#ifndef __MAIN_H
#define __MAIN_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include <stdlib.h>
#include "ifusi_error.h"
#include "ifusi_gpio.h"
#include "ifusi_uart.h"
#include "ifusi_timer.h"

#ifdef IFUSI_WIRELESS
#include "ifusi_wireless.h"
#endif



#define MESSAGE_QUEUE_SIZE 10

#endif