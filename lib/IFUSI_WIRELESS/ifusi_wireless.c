#include "ifusi_wireless.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_event.h"
#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_mac.h"
#include "ifusi_error.h"
#include "ifusi_timer.h"
#include "ifusi_gpio.h"
#include "ifusi_commands.h"
#include "ifusi_tasks.h"

static const char* wireless_tag = "ifusi_wireless";

typedef struct {
    uint8_t data[UINT8_MAX];
    uint8_t size;
} __attribute__((packed)) data_packet_t;


#define TRIGGER_OPCODE 0x10



volatile wireless_role_t wireless_role = WIRELESS_ROLE_UNDEFINED;
static const uint8_t BCAST_MAC_ADDRESS[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
volatile wireless_state_t wireless_state = WIRELESS_STATE_UNDEFINED;


//Function Declarations
static void nvs_init(void);
static void wifi_init(void);
static void init_esp_now(void);
static void add_esp_now_peer(const uint8_t* PEER_MAC, uint8_t channel, bool encryption);
static void transmit_esp_now_data(const uint8_t *peer_addr, const uint8_t *data, size_t len);
static void enter_broad_cast_mode(void);
static void parse_received_msg(const data_packet_t received_data);
static void on_data_sent(const esp_now_send_info_t *mac_addr, esp_now_send_status_t status);
static void on_data_recv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len);


void ifusi_wireless_init(void)
{
    wireless_state = WIRELESS_STATE_IDLE;
    nvs_init();
    wifi_init();
    init_esp_now();

    if (wireless_role == WIRELESS_ROLE_UNDEFINED) {
        ESP_LOGW(wireless_tag, "Wireless role is undefined. Please check the ROLE_SELECT_PIN configuration and restart the device.");
    } else {
        ESP_LOGI(wireless_tag, "Wireless role set to: %s", wireless_role == WIRELESS_ROLE_COMPUTER ? "COMPUTER" : "TRIGGER");

        if (wireless_role == WIRELESS_ROLE_COMPUTER)
        {
            // if we are the computer, we are only transmitting. So we need to broadcast our MAC to the trigger. 
            //The trigger will add us as a peer and then send us its mac to pair with us. 
            enter_broad_cast_mode();
        }
        else
        {
            // if we are the trigger, we are only receiving. So we need to wait for the computer to broadcast its MAC to us. 
            //Once we receive the broadcast, we will add the computer as a peer and then send our mac to the computer to pair with us. 
            ESP_LOGI(wireless_tag, "Waiting for broadcast from COMPUTER_ESP32...");
        }
    }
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

static void init_esp_now(void)
{
    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_data_sent));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_data_recv));
    wireless_role = getWirelessRoleSelectPinLevel() == 0 ? WIRELESS_ROLE_TRIGGER : WIRELESS_ROLE_COMPUTER;
}

// Callback when data is SENT
static void on_data_sent(const esp_now_send_info_t *mac_addr, esp_now_send_status_t status) {
    ESP_LOGI(wireless_tag, "Send Status: %s | Destination: " MACSTR, status == ESP_NOW_SEND_SUCCESS ? "Success" : "Fail", MAC2STR(mac_addr->des_addr));
}

// Callback when data is RECEIVED
static void on_data_recv(const esp_now_recv_info_t *recv_info, const uint8_t *data, int len) {
    data_packet_t received_data;
    if ( (len <= sizeof(received_data.data)) || (len <= 0) )
    {
        memcpy(&received_data.data, data, len);
        received_data.size = len;
    }
    else
    {
        ESP_LOGE(wireless_tag, "Received more data than can fit in buffer. Did NOT copy into local buffer, and missed msg");
        return;
    }



    ESP_LOGI(wireless_tag, "Received data: %.*s from " MACSTR, (int)received_data.size, (const char*)received_data.data, MAC2STR(recv_info->src_addr));
    if (wireless_state == WIRELESS_STATE_BROADCASTING && wireless_role == WIRELESS_ROLE_COMPUTER) {
        ESP_LOGI(wireless_tag, "Received data while broadcasting from " MACSTR ". Size: %d, Data: %.*s", MAC2STR(recv_info->src_addr), received_data.size, (int)received_data.size, (const char*)received_data.data);
        //at this point we are going to attempt to add the peer mac.
        add_esp_now_peer((uint8_t*)recv_info->src_addr, 0, false);
        esp_now_del_peer(BCAST_MAC_ADDRESS); //Remove the broadcast peer so we can communicate with the new peer.

        wireless_state = WIRELESS_STATE_IDLE; //Set the state to idle so we can communicate with the new peer.
    } else if (wireless_role == WIRELESS_ROLE_TRIGGER) {
        ESP_LOGI(wireless_tag, "Received data from " MACSTR ": %.*s", MAC2STR(recv_info->src_addr), (int)received_data.size, (const char*)received_data.data);
        

        //try to add the new peer. 
        add_esp_now_peer(recv_info->src_addr, 0, false);

        parse_received_msg(received_data);
        //respond
        transmit_esp_now_data(recv_info->src_addr, received_data.data, received_data.size); //send a response with the same data that we just received. 
    }
}

static void parse_received_msg(const data_packet_t received_data)
{
    uint8_t opcode = received_data.data[0];

    if (opcode == TRIGGER_OPCODE)
    {
        request_camera_trigger();
    }
}

static void add_esp_now_peer(const uint8_t* PEER_MAC, uint8_t channel, bool encryption)
{
    if (esp_now_is_peer_exist(PEER_MAC)) {
        ESP_LOGI(wireless_tag, "Peer already exists, skipping add.");
        return;
    }

    esp_now_peer_info_t peer_info = {};
    memcpy(peer_info.peer_addr, PEER_MAC, 6);
    peer_info.channel = channel;
    peer_info.encrypt = encryption;
    ESP_ERROR_CHECK(esp_now_add_peer(&peer_info));
    ESP_LOGI(wireless_tag, "Successfully added peer: " MACSTR, MAC2STR(PEER_MAC));
}

static void transmit_esp_now_data(const uint8_t *peer_addr, const uint8_t *data, size_t len)
{
    data_packet_t tx_packet;
 
    if (!peer_addr)
    {
        ESP_LOGE(wireless_tag, "Peer address is null, cannot transmit data");
        return;
    }

    if (!data || len == 0 || len > sizeof(tx_packet.data))
    {
        ESP_LOGE(wireless_tag, "Either data is null, or the length passed is 0 or larger than 256: Len %d", (uint16_t)len);
        return;
    }
 
    memcpy(tx_packet.data, data, len);
    tx_packet.size = len;

    esp_err_t err = esp_now_send(peer_addr, (uint8_t*)&tx_packet.data, tx_packet.size);

    if(err == ESP_ERR_ESPNOW_NOT_INIT)
    {
        ESP_LOGE(wireless_tag, "ERROR: ESP-NOW not initialized.");
    }
    else if(err == ESP_ERR_ESPNOW_NOT_FOUND)
    {
        ESP_LOGE(wireless_tag, "ERROR: Peer mac address is not recognized. Mac address: " MACSTR, MAC2STR(peer_addr));
    }
}

static void enter_broad_cast_mode(void)
{
    add_esp_now_peer(BCAST_MAC_ADDRESS, 0, false);
    wireless_state = WIRELESS_STATE_BROADCASTING;
    ESP_LOGI(wireless_tag, "Entered broadcast mode. Broadcasting to MAC: " MACSTR, MAC2STR(BCAST_MAC_ADDRESS));
}

void esp_modules_mac(uint8_t* my_mac)
{
    ESP_ERROR_CHECK(esp_read_mac(my_mac, ESP_MAC_WIFI_STA));
}

uint8_t esp_now_peer_list(uint8_t macList[][6], uint8_t max_peer_count)
{

    esp_now_peer_info_t peer;
    bool from_head = true;
    uint8_t peerCount = 0;

    while ((peerCount < max_peer_count) && (esp_now_fetch_peer(from_head, &peer) == ESP_OK))
    {
        from_head = false;
        memcpy(macList[peerCount], peer.peer_addr, 6);
        peerCount++;
    }

    return peerCount;
} 

void transmit_broadcast(void)
{
    transmit_esp_now_data(BCAST_MAC_ADDRESS, (uint8_t[3]){0x00, 0x00, 0x00}, 3);
}

void transmit_trigger(void)
{
    uint8_t trigger_msg = TRIGGER_OPCODE;

    esp_now_peer_info_t peer;
    esp_now_peer_num_t num;

    ESP_ERROR_CHECK(esp_now_get_peer_num(&num));
    bool from_head = true;
    while (esp_now_fetch_peer(from_head, &peer) == ESP_OK)
    {
        from_head = false;
        transmit_esp_now_data(peer.peer_addr, &trigger_msg, sizeof(trigger_msg));
    }
}