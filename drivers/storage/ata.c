#include "ata.h"
#include "../pci/pci.h"
#include "../../kernel/drivers/io.h"

static StorageDriveInfo g_drives[MAX_STORAGE_DEVS];
static int g_drive_count = 0;

static StorageControllerInfo g_controllers[8];
static int g_ctrl_count = 0;

static uint16_t ata_base_port(int bus) {
    return bus == 0 ? 0x1F0 : 0x170;
}

static uint16_t ata_ctrl_port(int bus) {
    return bus == 0 ? 0x3F6 : 0x376;
}

static int ata_wait_bsy(uint16_t base) {
    for (int i = 0; i < 100000; i++) {
        uint8_t st = inb(base + 7);
        if (st == 0xFF) return 0; /* Floating bus / no device */
        if ((st & 0x80) == 0) return 1;
    }
    return 0;
}

static int ata_wait_drq(uint16_t base) {
    for (int i = 0; i < 100000; i++) {
        uint8_t st = inb(base + 7);
        if (st == 0xFF || (st & 0x01) || (st & 0x20)) return 0;
        if (st & 0x08) return 1;
    }
    return 0;
}

static void inspect_partition_scheme(int idx) {
    uint8_t mbr[512];
    const char* unknown = "Unformatted";
    for (int i = 0; unknown[i]; i++) g_drives[idx].mbr_type[i] = unknown[i];
    g_drives[idx].mbr_type[11] = 0;

    if (g_drives[idx].is_atapi || g_drives[idx].sectors == 0) {
        const char* opt = "Optical/ATAPI";
        for (int i = 0; opt[i]; i++) g_drives[idx].mbr_type[i] = opt[i];
        g_drives[idx].mbr_type[13] = 0;
        return;
    }

    if (ata_read_sectors(idx, 0, 1, mbr) == 0) {
        if (mbr[510] == 0x55 && mbr[511] == 0xAA) {
            /* Check protective MBR partition type 0xEE for GPT */
            uint8_t ptype = mbr[446 + 4];
            const char* label = (ptype == 0xEE) ? "GPT Partitioned" : "MBR Partitioned";
            int k = 0;
            while (label[k] && k < 22) { g_drives[idx].mbr_type[k] = label[k]; k++; }
            g_drives[idx].mbr_type[k] = 0;
        }
    }
}

static void probe_ata_drive(uint8_t bus, uint8_t drive) {
    if (g_drive_count >= MAX_STORAGE_DEVS) return;

    uint16_t base = ata_base_port(bus);
    uint16_t ctrl = ata_ctrl_port(bus);
    (void)ctrl;

    if (inb(base + 7) == 0xFF) return;

    outb(base + 6, (uint8_t)(0xA0 | (drive << 4)));
    for (int i = 0; i < 4; i++) inb(base + 7);

    outb(base + 2, 0);
    outb(base + 3, 0);
    outb(base + 4, 0);
    outb(base + 5, 0);
    outb(base + 7, 0xEC); /* IDENTIFY */

    uint8_t status = inb(base + 7);
    if (status == 0 || status == 0xFF) return;

    int is_atapi = 0;
    if (!ata_wait_bsy(base)) return;

    uint8_t cl = inb(base + 4);
    uint8_t ch = inb(base + 5);
    if (cl == 0x14 && ch == 0xEB) {
        is_atapi = 1;
        outb(base + 7, 0xA1); /* IDENTIFY PACKET DEVICE */
        if (!ata_wait_bsy(base)) return;
    } else if (cl != 0 || ch != 0) {
        return;
    }

    if (!ata_wait_drq(base)) return;

    uint16_t id[256];
    for (int i = 0; i < 256; i++) {
        id[i] = inw(base);
    }

    StorageDriveInfo* d = &g_drives[g_drive_count];
    d->present  = 1;
    d->is_atapi = is_atapi;
    d->bus      = bus;
    d->drive    = drive;

    /* Extract ATA model string (words 27..46, big-endian pairs) */
    int pos = 0;
    for (int w = 27; w < 47; w++) {
        char c1 = (char)(id[w] >> 8);
        char c2 = (char)(id[w] & 0xFF);
        d->model[pos++] = c1;
        d->model[pos++] = c2;
    }
    d->model[40] = 0;
    while (pos > 0 && (d->model[pos - 1] == ' ' || d->model[pos - 1] == 0)) {
        d->model[--pos] = 0;
    }
    if (d->model[0] == 0) {
        const char* gen = is_atapi ? "Optical Drive" : "ATA Disk Drive";
        for (int i = 0; gen[i]; i++) d->model[i] = gen[i];
    }

    if (id[83] & (1 << 10)) {
        d->sectors = ((uint64_t)id[103] << 48) | ((uint64_t)id[102] << 32) |
                     ((uint64_t)id[101] << 16) | (uint64_t)id[100];
    } else {
        d->sectors = ((uint64_t)id[61] << 16) | (uint64_t)id[60];
    }
    d->size_mb = (d->sectors * 512ULL) / (1024ULL * 1024ULL);

    int idx = g_drive_count++;
    inspect_partition_scheme(idx);
}

void storage_hw_init(void) {
    g_drive_count = 0;
    g_ctrl_count  = 0;

    /* Enumerate PCI Storage Controllers (NVMe, AHCI, IDE) */
    int count = pci_get_device_count();
    for (int i = 0; i < count && g_ctrl_count < 8; i++) {
        const PciDevice* p = pci_get_device(i);
        if (p && p->class_code == 0x01) {
            StorageControllerInfo* sc = &g_controllers[g_ctrl_count++];
            sc->present     = 1;
            sc->bus         = p->bus;
            sc->slot        = p->slot;
            sc->func        = p->func;
            sc->vendor_id   = p->vendor_id;
            sc->device_id   = p->device_id;
            sc->subclass    = p->subclass;
            sc->type_name   = pci_class_name(p->class_code, p->subclass, p->prog_if);
            sc->vendor_name = pci_vendor_name(p->vendor_id);
        }
    }

    /* Probe real legacy/compatibility ATA PIO buses if present */
    probe_ata_drive(0, 0);
    probe_ata_drive(0, 1);
    probe_ata_drive(1, 0);
    probe_ata_drive(1, 1);
}

int storage_get_drive_count(void) {
    return g_drive_count;
}

const StorageDriveInfo* storage_get_drive(int idx) {
    if (idx < 0 || idx >= g_drive_count) return 0;
    return &g_drives[idx];
}

int storage_get_controller_count(void) {
    return g_ctrl_count;
}

const StorageControllerInfo* storage_get_controller(int idx) {
    if (idx < 0 || idx >= g_ctrl_count) return 0;
    return &g_controllers[idx];
}

int ata_read_sectors(int drive_idx, uint32_t lba, uint8_t count, void* buffer) {
    if (drive_idx < 0 || drive_idx >= g_drive_count || !buffer || count == 0) return -1;
    StorageDriveInfo* d = &g_drives[drive_idx];
    if (!d->present || d->is_atapi) return -1;

    uint16_t base = ata_base_port(d->bus);
    if (!ata_wait_bsy(base)) return -1;

    outb(base + 6, (uint8_t)(0xE0 | (d->drive << 4) | ((lba >> 24) & 0x0F)));
    outb(base + 2, count);
    outb(base + 3, (uint8_t)(lba & 0xFF));
    outb(base + 4, (uint8_t)((lba >> 8) & 0xFF));
    outb(base + 5, (uint8_t)((lba >> 16) & 0xFF));
    outb(base + 7, 0x20); /* READ SECTORS */

    uint16_t* dst = (uint16_t*)buffer;
    for (int s = 0; s < count; s++) {
        if (!ata_wait_bsy(base) || !ata_wait_drq(base)) return -1;
        for (int w = 0; w < 256; w++) {
            dst[s * 256 + w] = inw(base);
        }
    }
    return 0;
}

int ata_write_sectors(int drive_idx, uint32_t lba, uint8_t count, const void* buffer) {
    if (drive_idx < 0 || drive_idx >= g_drive_count || !buffer || count == 0) return -1;
    StorageDriveInfo* d = &g_drives[drive_idx];
    if (!d->present || d->is_atapi) return -1;

    uint16_t base = ata_base_port(d->bus);
    if (!ata_wait_bsy(base)) return -1;

    outb(base + 6, (uint8_t)(0xE0 | (d->drive << 4) | ((lba >> 24) & 0x0F)));
    outb(base + 2, count);
    outb(base + 3, (uint8_t)(lba & 0xFF));
    outb(base + 4, (uint8_t)((lba >> 8) & 0xFF));
    outb(base + 5, (uint8_t)((lba >> 16) & 0xFF));
    outb(base + 7, 0x30); /* WRITE SECTORS */

    const uint16_t* src = (const uint16_t*)buffer;
    for (int s = 0; s < count; s++) {
        if (!ata_wait_bsy(base) || !ata_wait_drq(base)) return -1;
        for (int w = 0; w < 256; w++) {
            outw(base, src[s * 256 + w]);
        }
    }

    /* Wait for disk write to finalize */
    if (!ata_wait_bsy(base)) return -1;

    /* Flush cache command (0xE7) */
    outb(base + 7, 0xE7);
    ata_wait_bsy(base);

    return 0;
}
