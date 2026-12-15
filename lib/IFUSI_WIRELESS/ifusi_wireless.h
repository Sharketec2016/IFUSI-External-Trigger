#ifndef __IFUSI_WIRELESS_H
#define __IFUSI_WIRELESS_H
#include <stdint.h>

#define ESP_NOW_MAX_NUM_PEERS 1


typedef enum {
    WIRELESS_STATE_UNDEFINED = -1, /**< The device's state is undefined */
    WIRELESS_STATE_IDLE = 0, /**< The device is idle */
    WIRELESS_STATE_TRANSMITTING = 1, /**< The device is transmitting data */
    WIRELESS_STATE_RECEIVING = 2, /**< The device is receiving data */
    WIRELESS_STATE_BROADCASTING = 3, /**< The device is broadcasting data */
} wireless_state_t;

typedef enum {
    WIRELESS_ROLE_UNDEFINED = -1, /**< The device's role is undefined */
    WIRELESS_ROLE_COMPUTER = 0, /**< The device is acting as the computer */
    WIRELESS_ROLE_TRIGGER = 1, /**< The device is acting as the trigger */
} wireless_role_t;

extern volatile wireless_state_t wireless_state;
extern volatile wireless_role_t wireless_role;

void ifusi_wireless_init(void);
void transmit_broadcast(void);
void transmit_trigger(void);
void esp_modules_mac(uint8_t* my_mac);

/**
 * @brief Fill the passed pointer with all mac addresses of connected/added peers and return the number of peers found
 * 
 * @param macList 
 */
uint8_t esp_now_peer_list(uint8_t macList[][6], uint8_t max_peer_count);

#define WIRELESS_STATE_STR(s) ( \
    (s) == WIRELESS_STATE_UNDEFINED    ? "WIRELESS_STATE_UNDEFINED"    : \
    (s) == WIRELESS_STATE_IDLE         ? "WIRELESS_STATE_IDLE"         : \
    (s) == WIRELESS_STATE_TRANSMITTING ? "WIRELESS_STATE_TRANSMITTING" : \
    (s) == WIRELESS_STATE_RECEIVING    ? "WIRELESS_STATE_RECEIVING"    : \
    (s) == WIRELESS_STATE_BROADCASTING ? "WIRELESS_STATE_BROADCASTING" : \
                                         "UNKNOWN_STATE")

#define WIRELESS_ROLE_STR(r) ( \
    (r) == WIRELESS_ROLE_UNDEFINED      ? "WIRELESS_ROLE_UNDEFINED"      : \
    (r) == WIRELESS_ROLE_COMPUTER      ? "WIRELESS_ROLE_COMPUTER"      : \
    (r) == WIRELESS_ROLE_TRIGGER       ? "WIRELESS_ROLE_TRIGGER"       : \
                                         "UNKNOWN_ROLE")




#endif