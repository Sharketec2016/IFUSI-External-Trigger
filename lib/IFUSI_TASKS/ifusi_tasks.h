//
// Created by matt on 9/14/26.
//

#ifndef LEDBLINK__IFUSI_APP_TASKS_H
#define LEDBLINK__IFUSI_APP_TASKS_H


#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"


void init_rtos_tasks(void);
void request_camera_trigger(void);


#endif //LEDBLINK__IFUSI_APP_TASKS_H
