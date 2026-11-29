#ifndef ZENO_NET_H
#define ZENO_NET_H

#include <stdint.h>

typedef enum {
    WIFI_HW_NONE = 0,
    WIFI_HW_UNSUPPORTED_FIRMWARE = 1,
    WIFI_HW_CONNECTED = 2
} WifiHardwareStatus;

typedef struct {
    int               eth_present;
    int               eth_link_up;
    uint16_t          eth_vendor_id;
    uint16_t          eth_device_id;
    const char*       eth_name;
    uint8_t           mac[6];
    uint8_t           ipv4[4];
    int               dhcp_ok;

    WifiHardwareStatus wifi_status;
    int                wifi_present;
    uint16_t           wifi_vendor_id;
    uint16_t           wifi_device_id;
    const char*        wifi_chip_name;
    const char*        wifi_message;
} NetworkHardwareState;

void net_hw_init(void);
const NetworkHardwareState* net_get_state(void);
int  net_probe_dhcp_or_link(void);

#endif
