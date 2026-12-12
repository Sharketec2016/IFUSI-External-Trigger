//
// Created by matt on 9/14/26.
//

#ifndef LEDBLINK__IFUSI_APP_TASKS_H
#define LEDBLINK__IFUSI_APP_TASKS_H


#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

void uart_event_task(void *pvParameters);


#ifdef IFUSI_DEBUG
/**
 * @brief Task to blink the debug LED on the dev board at 2 Hz.
 *
 * This task toggles the state of the debug LED every 1000 ms, and is used to indicate that the RTOS is running.
 *
 * @param pvParameter
 */
void debugLedTask(void* pvParameter);
#endif

#ifdef IFUSI_WIRELESS
/**
 * @brief Task to broadcast data over ESP-NOW.
 *
 * This task broadcasts data over ESP-NOW every 1000 ms, and is used to indicate that the RTOS is running.
 *
 * @param pvParameter
 */
void broadcastTask(void *pvParameters);


#endif //IFUSI_WIRELESS


#endif //LEDBLINK__IFUSI_APP_TASKS_H
