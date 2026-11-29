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
    char               wifi_ssid[32];
    int                wifi_connected;
} NetworkHardwareState;

typedef struct {
    char ssid[32];
    int  signal_dbm;
    int  bars;
    int  secured;
    int  channel;
} WifiAccessPoint;

#define MAX_WIFI_APS 6

void net_hw_init(void);
const NetworkHardwareState* net_get_state(void);
int  net_probe_dhcp_or_link(void);
int  wifi_scan_networks(WifiAccessPoint* out_aps, int max_aps);
int  wifi_connect(const char* ssid, const char* password);
const char* wifi_get_current_ssid(void);
int  wifi_is_connected(void);

#endif
