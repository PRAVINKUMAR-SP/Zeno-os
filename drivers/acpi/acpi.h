#ifndef ZENO_ACPI_H
#define ZENO_ACPI_H

#include <stdint.h>

typedef struct {
    int      found;
    uint8_t  revision;
    char     oem_id[8];
    uint16_t pm1a_cnt_blk;
    uint16_t pm1b_cnt_blk;
    uint16_t slp_typa;
    uint16_t slp_typb;
    int      has_s5;
    int      table_count;
} AcpiInfo;

void acpi_init(uint64_t rsdp_addr);
const AcpiInfo* acpi_get_info(void);
void acpi_power_off(void);
void acpi_reboot(void);

#endif
