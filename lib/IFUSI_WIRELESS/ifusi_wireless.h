#ifndef __IFUSI_WIRELESS_H
#define __IFUSI_WIRELESS_H

typedef enum {
    WIRELESS_STATE_UNDEFINED = -1, /**< The device's state is undefined */
    WIRELESS_STATE_IDLE = 0, /**< The device is idle */
    WIRELESS_STATE_TRANSMITTING = 1, /**< The device is transmitting data */
    WIRELESS_STATE_RECEIVING = 2, /**< The device is receiving data */
    WIRELESS_STATE_BROADCASTING = 3, /**< The device is broadcasting data */
} wireless_state_t;

typedef enum {
    WIRELESS_ROL_UNEFINED = -1, /**< The device's role is undefined */
    WIRELESS_ROLE_COMPUTER = 0, /**< The device is acting as the computer */
    WIRELESS_ROLE_TRIGGER = 1, /**< The device is acting as the trigger */
} wireless_role_t;

extern wireless_state_t wireless_state;
extern wireless_role_t wireless_role;

void register_proper_macaddress(void);
void ifusi_wireless_init(void);
void broadcast_station(void);
void transmit_trigger(void);

#endif