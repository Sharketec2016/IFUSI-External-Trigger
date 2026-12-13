#include "main.h"

static const char* TAG = "main";

void setup()
{
    ESP_LOGI(TAG, "Starting IFUSI Project Setup...");
    configure_gpio_pins();
  
#ifdef IFUSI_PHASE_DEBUG
    ESP_LOGD(TAG, "Configuring IFUSI timer for phase debugging...");
    configure_ifusi_timer();
#endif //IFUSI_PHASE_DEBUG

#ifdef IFUSI_WIRELESS
    ESP_LOGI(TAG, "Initializing IFUSI wireless functionality...");
    ifusi_wireless_init();
#endif


    init_uart();
    init_rtos_tasks();

}

void app_main() 
{
    setup();

    ESP_LOGI(TAG, "IFUSI Project Setup Complete. Entering main loop...");
    while(1)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
        taskYIELD();
    }
    
}
