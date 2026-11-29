#ifndef ZENO_USB_H
#define ZENO_USB_H

#include <stdint.h>
#include <stddef.h>

#define MAX_USB_CONTROLLERS 8
#define MAX_USB_DEVICES     16

typedef enum {
    USB_TYPE_UHCI = 0,
    USB_TYPE_OHCI = 1,
    USB_TYPE_EHCI = 2,
    USB_TYPE_XHCI = 3,
    USB_TYPE_UNKNOWN = 4
} UsbControllerType;

typedef struct {
    int               present;
    uint8_t           bus, slot, func;
    uint16_t          vendor_id;
    uint16_t          device_id;
    UsbControllerType type;
    const char*       type_name;
    const char*       vendor_name;
    uint64_t          mmio_base;
    uint32_t          ports;
    uint16_t          version_major;
    uint16_t          version_minor;
} UsbControllerInfo;

typedef struct {
    int         present;
    int         ctrl_idx;
    uint8_t     port;
    const char* class_name;
    const char* product_name;
    uint16_t    vendor_id;
    uint16_t    product_id;
    int         speed_mbps;
} UsbDeviceInfo;

void                     usb_init(void);
int                      usb_get_controller_count(void);
const UsbControllerInfo* usb_get_controller(int idx);
int                      usb_get_device_count(void);
const UsbDeviceInfo*     usb_get_device(int idx);

#endif /* ZENO_USB_H */
