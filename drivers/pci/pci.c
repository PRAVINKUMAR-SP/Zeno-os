#include "pci.h"
#include "../../kernel/drivers/io.h"

#define PCI_CONFIG_ADDR 0xCF8
#define PCI_CONFIG_DATA 0xCFC

static PciDevice g_devices[MAX_PCI_DEVICES];
static int g_dev_count = 0;

uint32_t pci_config_read32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset) {
    uint32_t addr = 0x80000000U
                  | ((uint32_t)bus << 16)
                  | ((uint32_t)(slot & 0x1F) << 11)
                  | ((uint32_t)(func & 0x07) << 8)
                  | ((uint32_t)(offset & 0xFC));
    outl(PCI_CONFIG_ADDR, addr);
    return inl(PCI_CONFIG_DATA);
}

void pci_config_write32(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset, uint32_t value) {
    uint32_t addr = 0x80000000U
                  | ((uint32_t)bus << 16)
                  | ((uint32_t)(slot & 0x1F) << 11)
                  | ((uint32_t)(func & 0x07) << 8)
                  | ((uint32_t)(offset & 0xFC));
    outl(PCI_CONFIG_ADDR, addr);
    outl(PCI_CONFIG_DATA, value);
}

void pci_enable_bus_master(const PciDevice* dev) {
    if (!dev) return;
    uint32_t cmd = pci_config_read32(dev->bus, dev->slot, dev->func, 0x04);
    cmd |= 0x07; /* I/O Space + Memory Space + Bus Master */
    pci_config_write32(dev->bus, dev->slot, dev->func, 0x04, cmd);
}

static void probe_function(uint8_t bus, uint8_t slot, uint8_t func) {
    if (g_dev_count >= MAX_PCI_DEVICES) return;

    uint32_t id = pci_config_read32(bus, slot, func, 0x00);
    uint16_t vendor = (uint16_t)(id & 0xFFFF);
    if (vendor == 0xFFFF || vendor == 0x0000) return;

    uint16_t dev_id = (uint16_t)((id >> 16) & 0xFFFF);
    uint32_t class_reg = pci_config_read32(bus, slot, func, 0x08);
    uint32_t hdr_reg   = pci_config_read32(bus, slot, func, 0x0C);
    uint32_t intr_reg  = pci_config_read32(bus, slot, func, 0x3C);

    PciDevice* d = &g_devices[g_dev_count++];
    d->bus         = bus;
    d->slot        = slot;
    d->func        = func;
    d->vendor_id   = vendor;
    d->device_id   = dev_id;
    d->revision    = (uint8_t)(class_reg & 0xFF);
    d->prog_if     = (uint8_t)((class_reg >> 8) & 0xFF);
    d->subclass    = (uint8_t)((class_reg >> 16) & 0xFF);
    d->class_code  = (uint8_t)((class_reg >> 24) & 0xFF);
    d->header_type = (uint8_t)((hdr_reg >> 16) & 0xFF);
    d->irq_line    = (uint8_t)(intr_reg & 0xFF);

    for (int b = 0; b < 6; b++) {
        d->bar[b] = pci_config_read32(bus, slot, func, (uint8_t)(0x10 + b * 4));
    }
}

void pci_init(void) {
    g_dev_count = 0;
    for (int bus = 0; bus < 8; bus++) {
        for (int slot = 0; slot < 32; slot++) {
            uint32_t id0 = pci_config_read32((uint8_t)bus, (uint8_t)slot, 0, 0x00);
            if ((id0 & 0xFFFF) == 0xFFFF) continue;

            uint32_t hdr = pci_config_read32((uint8_t)bus, (uint8_t)slot, 0, 0x0C);
            int multi = ((hdr >> 16) & 0x80) != 0;

            probe_function((uint8_t)bus, (uint8_t)slot, 0);
            if (multi) {
                for (int func = 1; func < 8; func++) {
                    probe_function((uint8_t)bus, (uint8_t)slot, (uint8_t)func);
                }
            }
        }
    }
}

int pci_get_device_count(void) {
    return g_dev_count;
}

const PciDevice* pci_get_device(int index) {
    if (index < 0 || index >= g_dev_count) return 0;
    return &g_devices[index];
}

const PciDevice* pci_find_class(uint8_t class_code, uint8_t subclass) {
    for (int i = 0; i < g_dev_count; i++) {
        if (g_devices[i].class_code == class_code && g_devices[i].subclass == subclass) {
            return &g_devices[i];
        }
    }
    return 0;
}

const PciDevice* pci_find_vendor_device(uint16_t vendor_id, uint16_t device_id) {
    for (int i = 0; i < g_dev_count; i++) {
        if (g_devices[i].vendor_id == vendor_id && g_devices[i].device_id == device_id) {
            return &g_devices[i];
        }
    }
    return 0;
}

const char* pci_vendor_name(uint16_t vendor_id) {
    switch (vendor_id) {
        case 0x8086: return "Intel";
        case 0x1022: return "AMD";
        case 0x10DE: return "NVIDIA";
        case 0x10EC: return "Realtek";
        case 0x1AF4: return "Red Hat VirtIO";
        case 0x1234: return "QEMU/Bochs";
        case 0x1B36: return "QEMU PCIe";
        case 0x14E4: return "Broadcom";
        case 0x168C: return "Qualcomm Atheros";
        case 0x14C3: return "MediaTek";
        case 0x144D: return "Samsung";
        case 0x15B7: return "SanDisk/WD";
        case 0xC0A9: return "Crucial/Micron";
        default:     return "PCI Vendor";
    }
}

const char* pci_class_name(uint8_t class_code, uint8_t subclass, uint8_t prog_if) {
    switch (class_code) {
        case 0x01:
            if (subclass == 0x01) return "IDE Storage";
            if (subclass == 0x06) return "AHCI SATA Controller";
            if (subclass == 0x08) return "NVMe SSD Controller";
            return "Mass Storage";
        case 0x02:
            if (subclass == 0x00) return "Ethernet Adapter";
            if (subclass == 0x80) return "Wi-Fi Wireless Controller";
            return "Network Adapter";
        case 0x03:
            if (subclass == 0x00) return "VGA Display GPU";
            return "Display Controller";
        case 0x04:
            if (subclass == 0x03) return "HD Audio Controller";
            if (subclass == 0x01) return "AC97 Audio Device";
            return "Multimedia Audio";
        case 0x05:
            return "Memory Controller";
        case 0x06:
            if (subclass == 0x00) return "Host/PCI Bridge";
            if (subclass == 0x01) return "ISA/LPC Bridge";
            if (subclass == 0x04) return "PCI-to-PCI Bridge";
            return "System Bridge";
        case 0x0C:
            if (subclass == 0x03) {
                if (prog_if == 0x30) return "USB 3.0 xHCI";
                if (prog_if == 0x20) return "USB 2.0 EHCI";
                if (prog_if == 0x00) return "USB 1.1 UHCI";
                return "USB Controller";
            }
            if (subclass == 0x05) return "SMBus Controller";
            return "Serial Bus";
        case 0x0D:
            if (subclass == 0x11) return "Bluetooth Controller";
            return "Wireless Controller";
        default:
            return "PCI Peripheral";
    }
}
