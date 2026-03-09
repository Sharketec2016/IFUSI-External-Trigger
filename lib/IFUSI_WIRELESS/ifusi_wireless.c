#include "ifusi_wireless.h"

static const char* tag = "ESP_NOW_P2P";


// Replace with the MAC Address of the OTHER ESP32
uint8_t PEER_MAC[] = {0x24, 0x6F, 0x28, 0xAE, 0xD5, 0x10};

data_packet_t received_data;
data_packet_t transmit_data;


void nvs_init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

}

void wifi_init(void)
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
        memcpy(&received_data, data, sizeof(received_data));
        ESP_LOGI(tag, "Received from " MACSTR ": %s (Val: %ld)", MAC2STR(recv_info->src_addr), received_data.payload, received_data.count);
    }

    //TODO add this received data packet to a queue and notify another task that we have received data. 
}


void init_esp_now(void)
{
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_data_sent));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));
}


void add_esp_now_peer(uint8_t* PEER_MAC, uint8_t channel, bool encryption)
{
    esp_now_peer_info_t peer_info = {};
    memcpy(&peer_info, PEER_MAC, sizeof(esp_now_peer_info_t));
    peer_info.channel = channel;
    peer_info.encrypt = encryption;
    ESP_ERROR_CHECK(esp_now_add_peer(&peer_info));
}

void transmit_esp_now_data(uint8_t* PEER_MAC, char* msg, uint8_t msg_length, uint32_t count)
{
    data_packet_t tx_packet;
    memcpy(tx_packet.payload, msg, msg_length);
    tx_packet.count = count;

    esp_err_t err = esp_now_send(PEER_MAC, (uint8_t*)&tx_packet, sizeof(tx_packet));

    if(err == ESP_ERR_ESPNOW_CHAN)
    {
        ESP_LOGE(tag, "ERROR: Passed peer mac address is not recognized. Please add peer before trying to communicate. Mac address: ", MACSTR, MAC2STR(PEER_MAC));
    }
}



