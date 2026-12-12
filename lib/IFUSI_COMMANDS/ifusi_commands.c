#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "ifusi_error.h"
#include "ifusi_commands.h"
#include "ifusi_uart.h"
#include "ifusi_gpio.h"
#include "ifusi_timer.h"

#ifdef IFUSI_WIRELESS
#include "ifusi_wireless.h"
#endif


static const char* TAG_CMDS = "ifusi_commands";



void change_blink_modulus(uint16_t val)
{
    blink_modulus = val; 
}

void turn_trigger_on(void)
{
    setTriggerPinHigh();
}

void turn_trigger_off(void)
{
    setTriggerPinLow();
}

void trigger_cameras(void)
{
    setTriggerPinLow();
    vTaskDelay(pdMS_TO_TICKS(100));
    setTriggerPinHigh();
    vTaskDelay(pdMS_TO_TICKS(100));
    setTriggerPinLow();
}






