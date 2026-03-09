#ifndef __IFUSI_WIRELESS_H
#define __IFUSI_WIRELESS_H

#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "ifusi_error.h"


typedef struct {
    char payload[32];
    uint32_t count;
} __attribute__((packed)) data_packet_t;

void nvs_init(void);
void wifi_init(void);
void init_esp_now(void);
void add_esp_now_peer(uint8_t* PEER_MAC, uint8_t channel, bool encryption);
void transmit_esp_now_data(uint8_t* PEER_MAC, char* msg, uint8_t msg_length, uint32_t count);




#endif