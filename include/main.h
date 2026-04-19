#ifndef __MAIN__
#define __MAIN__

#include <stdint.h>

/* Bluetooth operational state exposed to display and sink modules */
typedef enum {
    BT_STATE_OFF = 0,        /* BT stack idle, not advertising */
    BT_STATE_DISCOVERABLE,   /* Advertising, waiting for connection */
    BT_STATE_CONNECTED,      /* A2DP device connected */
} bt_state_t;

extern uint8_t bt_state;

#endif
