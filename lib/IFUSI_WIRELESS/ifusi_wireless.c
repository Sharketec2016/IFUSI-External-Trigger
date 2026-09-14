#include "ifusi_wireless.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "ifusi_error.h"
#include "ifusi_timer.h"
static const char* tag = "ESP_NOW_P2P";


uint8_t CAMERA_LED_BLINK_ESP32[] = {0xE4, 0x65, 0xB8, 0x82, 0x57, 0x9C};
uint8_t COMPUTER_ESP32[] = {0xE4, 0x65, 0xB8, 0x83, 0xC8, 0x44};
uint8_t PEER_MAC_ADDRESS[6] = {0};


typedef struct {
    uint16_t period;
} __attribute__((packed)) data_packet_t;

//Function Declarations
static void nvs_init(void);
static void wifi_init(void);
static void init_esp_now(void);
static void add_esp_now_peer(uint8_t* PEER_MAC, uint8_t channel, bool encryption);
static void transmit_esp_now_data(uint16_t period);


void ifusi_wireless_init(void)
{
    nvs_init();
    wifi_init();
    init_esp_now();

    register_proper_macaddress();
}

static void nvs_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

}

static void wifi_init(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
}

// Callback when data is SENT
static void on_data_sent(const esp_now_send_info_t *mac_addr, esp_now_send_status_t status) {
    ESP_LOGI(tag, "Send Status: %s", status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail");
}

// Callback when data is RECEIVED
static void on_data_recv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
    data_packet_t received_data;
    if (len == sizeof(data_packet_t)) {
        memcpy(&received_data, data, sizeof(data_packet_t));

        ESP_LOGI(tag, "Packet Received. Value received: %d", received_data.period);
        #ifdef IFUSI_PHASE_DEBUG
        blink_modulus = received_data.period;
        #endif
    
    }
    else
    {
        ESP_LOGW(tag, "WARNING: Received a packet whose length differed from expectation. Expected: %d, Received: %d", (int)sizeof(data_packet_t), len);
    }
}


static void init_esp_now(void)
{
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_data_sent));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));
}


void add_esp_now_peer(uint8_t* PEER_MAC, uint8_t channel, bool encryption)
{
    if (esp_now_is_peer_exist(PEER_MAC)) {
        ESP_LOGI(tag, "Peer already exists, skipping add.");
        return;
    }

    esp_now_peer_info_t peer_info = {};
    memcpy(peer_info.peer_addr, PEER_MAC, 6);
    peer_info.channel = channel;
    peer_info.encrypt = encryption;
    ESP_ERROR_CHECK(esp_now_add_peer(&peer_info));
    ESP_LOGI(tag, "Successfully added peer: " MACSTR, MAC2STR(PEER_MAC));
}

void transmit_esp_now_data(uint16_t period)
{
    data_packet_t tx_packet;
    tx_packet.period = period;

    esp_err_t err = esp_now_send(PEER_MAC_ADDRESS, (uint8_t*)&tx_packet, sizeof(tx_packet));

    if(err == ESP_ERR_ESPNOW_NOT_INIT)
    {
        ESP_LOGE(tag, "ERROR: ESP-NOW not initialized.");
    }
    else if(err == ESP_ERR_ESPNOW_NOT_FOUND)
    {
        ESP_LOGE(tag, "ERROR: Peer mac address is not recognized. Mac address: " MACSTR, MAC2STR(PEER_MAC_ADDRESS));
    }
}

void register_proper_macaddress(void)
{
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);

    ESP_LOGI(tag, "Current MAC: " MACSTR, MAC2STR(mac));

    // memcmp returns 0 if they are equal
    if(memcmp(mac, COMPUTER_ESP32, 6) == 0)
    {
        ESP_LOGI(tag, "Board identified as: COMPUTER_ESP32. Adding CAMERA_LED_BLINK_ESP32 as peer.");
        add_esp_now_peer(CAMERA_LED_BLINK_ESP32, 0, false);
        memcpy(PEER_MAC_ADDRESS, CAMERA_LED_BLINK_ESP32, 6);
    }
    else if(memcmp(mac, CAMERA_LED_BLINK_ESP32, 6) == 0)
    {
        ESP_LOGI(tag, "Board identified as: CAMERA_LED_BLINK_ESP32. Adding COMPUTER_ESP32 as peer.");
        add_esp_now_peer(COMPUTER_ESP32, 0, false);
        memcpy(PEER_MAC_ADDRESS, COMPUTER_ESP32, 6);
    }
    else
    {
        ESP_LOGW(tag, "Board MAC does not match COMPUTER_ESP32 or CAMERA_LED_BLINK_ESP32.");
    }
}
