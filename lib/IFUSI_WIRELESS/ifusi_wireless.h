#ifndef __IFUSI_WIRELESS_H
#define __IFUSI_WIRELESS_H

#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "ifusi_error.h"
#include "ifusi_timer.h"


typedef struct {
    uint16_t period;
} __attribute__((packed)) data_packet_t;

extern uint8_t PEER_MAC_ADDRESS[6];

void nvs_init(void);
void wifi_init(void);
void init_esp_now(void);
void add_esp_now_peer(uint8_t* PEER_MAC, uint8_t channel, bool encryption);
void transmit_esp_now_data(uint16_t period);
void register_proper_macaddress(void);




#endif