#ifndef ZENO_ATA_H
#define ZENO_ATA_H

#include <stdint.h>

#define MAX_STORAGE_DEVS 8

typedef struct {
    int      present;
    int      is_atapi;
    uint8_t  bus;      /* 0 = primary, 1 = secondary */
    uint8_t  drive;    /* 0 = master, 1 = slave */
    char     model[44];
    uint64_t sectors;
    uint64_t size_mb;
    char     mbr_type[24]; /* "GPT Protective", "MBR", "Raw/Empty" */
} StorageDriveInfo;

typedef struct {
    int      present;
    uint8_t  bus, slot, func;
    uint16_t vendor_id;
    uint16_t device_id;
    uint8_t  subclass;
    const char* type_name;
    const char* vendor_name;
} StorageControllerInfo;

void storage_hw_init(void);
int  storage_get_drive_count(void);
const StorageDriveInfo* storage_get_drive(int idx);
int  storage_get_controller_count(void);
const StorageControllerInfo* storage_get_controller(int idx);
int  ata_read_sectors(int drive_idx, uint32_t lba, uint8_t count, void* buffer);
int  ata_write_sectors(int drive_idx, uint32_t lba, uint8_t count, const void* buffer);

#endif
