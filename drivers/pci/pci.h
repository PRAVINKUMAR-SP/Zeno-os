#ifndef ZENO_PCI_H
#define ZENO_PCI_H

#include <stdint.h>

#define MAX_PCI_DEVICES 64

typedef struct {
    uint8_t  bus;
    uint8_t  slot;
    uint8_t  func;
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t  class_code;
    uint8_t  subclass;
    uint8_t  prog_if;
    uint8_t  revision;
    uint8_t  header_type;
    uint8_t  irq_line;
    uint32_t bar[6];
} PciDevice;

void pci_init(void);
int  pci_get_device_count(void);
const PciDevice* pci_get_device(int index);
const PciDevice* pci_find_class(uint8_t class_code, uint8_t subclass);
const PciDevice* pci_find_vendor_device(uint16_t vendor_id, uint16_t device_id);

uint32_t pci_config_read32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset);
void     pci_config_write32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset, uint32_t value);
void     pci_enable_bus_master(const PciDevice* dev);

const char* pci_vendor_name(uint16_t vendor_id);
const char* pci_class_name(uint8_t class_code, uint8_t subclass, uint8_t prog_if);

#endif
