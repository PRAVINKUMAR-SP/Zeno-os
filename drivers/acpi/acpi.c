#include "acpi.h"
#include "../../kernel/drivers/io.h"

typedef struct __attribute__((packed)) {
    char     signature[8];
    uint8_t  checksum;
    char     oem_id[6];
    uint8_t  revision;
    uint32_t rsdt_addr;
    uint32_t length;
    uint64_t xsdt_addr;
    uint8_t  ext_checksum;
    uint8_t  reserved[3];
} AcpiRsdp;

typedef struct __attribute__((packed)) {
    char     signature[4];
    uint32_t length;
    uint8_t  revision;
    uint8_t  checksum;
    char     oem_id[6];
    char     oem_table_id[8];
    uint32_t oem_revision;
    uint32_t creator_id;
    uint32_t creator_revision;
} AcpiSdtHeader;

typedef struct __attribute__((packed)) {
    AcpiSdtHeader hdr;
    uint32_t firmware_ctrl;
    uint32_t dsdt;
    uint8_t  reserved;
    uint8_t  preferred_pm_profile;
    uint16_t sci_int;
    uint32_t smi_cmd;
    uint8_t  acpi_enable;
    uint8_t  acpi_disable;
    uint8_t  s4bios_req;
    uint8_t  pstate_cnt;
    uint32_t pm1a_evt_blk;
    uint32_t pm1b_evt_blk;
    uint32_t pm1a_cnt_blk;
    uint32_t pm1b_cnt_blk;
} AcpiFadt;

static AcpiInfo g_acpi;

static int mem_eq(const char* a, const char* b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

static void parse_dsdt_s5(const AcpiSdtHeader* dsdt) {
    if (!dsdt || dsdt->length < sizeof(AcpiSdtHeader) + 8) return;
    const uint8_t* ptr = (const uint8_t*)dsdt + sizeof(AcpiSdtHeader);
    uint32_t len = dsdt->length - (uint32_t)sizeof(AcpiSdtHeader);

    for (uint32_t i = 0; i + 8 < len; i++) {
        if (ptr[i] == '_' && ptr[i+1] == 'S' && ptr[i+2] == '5' && ptr[i+3] == '_') {
            /* AML NameOp "_S5_" PackageOp */
            const uint8_t* p = &ptr[i + 4];
            if (*p == 0x12) { /* PackageOp */
                p++;
                /* Skip PkgLength encoding */
                uint8_t pkg_lead = *p++;
                p += (pkg_lead >> 6);
                p++; /* NumElements */
                if (*p == 0x0A) p++; /* BytePrefix */
                g_acpi.slp_typa = (uint16_t)((*p++) << 10);
                if (*p == 0x0A) p++;
                g_acpi.slp_typb = (uint16_t)((*p) << 10);
                g_acpi.has_s5 = 1;
                return;
            }
        }
    }
}

void acpi_init(uint64_t rsdp_addr) {
    for (int i = 0; i < (int)sizeof(g_acpi); i++) ((uint8_t*)&g_acpi)[i] = 0;

    if (rsdp_addr == 0) return;
    const AcpiRsdp* rsdp = (const AcpiRsdp*)rsdp_addr;
    if (!mem_eq(rsdp->signature, "RSD PTR ", 8)) return;

    g_acpi.found = 1;
    g_acpi.revision = rsdp->revision;
    for (int i = 0; i < 6; i++) g_acpi.oem_id[i] = rsdp->oem_id[i];
    g_acpi.oem_id[6] = 0;

    if (rsdp->rsdt_addr != 0) {
        const AcpiSdtHeader* rsdt = (const AcpiSdtHeader*)(uint64_t)rsdp->rsdt_addr;
        if (mem_eq(rsdt->signature, "RSDT", 4) && rsdt->length >= sizeof(AcpiSdtHeader)) {
            int entries = (int)((rsdt->length - sizeof(AcpiSdtHeader)) / 4);
            const uint32_t* ptrs = (const uint32_t*)((const uint8_t*)rsdt + sizeof(AcpiSdtHeader));
            g_acpi.table_count = entries;
            for (int i = 0; i < entries; i++) {
                const AcpiSdtHeader* h = (const AcpiSdtHeader*)(uint64_t)ptrs[i];
                if (mem_eq(h->signature, "FACP", 4)) {
                    const AcpiFadt* fadt = (const AcpiFadt*)h;
                    g_acpi.pm1a_cnt_blk = (uint16_t)fadt->pm1a_cnt_blk;
                    g_acpi.pm1b_cnt_blk = (uint16_t)fadt->pm1b_cnt_blk;
                    if (fadt->dsdt != 0) {
                        parse_dsdt_s5((const AcpiSdtHeader*)(uint64_t)fadt->dsdt);
                    }
                }
            }
        }
    }
}

const AcpiInfo* acpi_get_info(void) {
    return &g_acpi;
}

void acpi_power_off(void) {
    __asm__ volatile ("cli");
    if (g_acpi.has_s5 && g_acpi.pm1a_cnt_blk != 0) {
        outw(g_acpi.pm1a_cnt_blk, (uint16_t)(g_acpi.slp_typa | (1 << 13)));
        if (g_acpi.pm1b_cnt_blk != 0) {
            outw(g_acpi.pm1b_cnt_blk, (uint16_t)(g_acpi.slp_typb | (1 << 13)));
        }
    }
    /* QEMU / Bochs standard poweroff fallback */
    outw(0x604, 0x2000);
    outw(0xB004, 0x2000);
    outw(0x4004, 0x3400);
    for (;;) __asm__ volatile ("hlt");
}

void acpi_reboot(void) {
    __asm__ volatile ("cli");
    /* PCI CF9 System Reset */
    uint8_t cf9 = inb(0xCF9) & ~0x0E;
    outb(0xCF9, cf9 | 0x02);
    outb(0xCF9, cf9 | 0x06);
    /* Legacy 8042 KBC pulse reset */
    for (int i = 0; i < 10000; i++) {
        if ((inb(0x64) & 0x02) == 0) break;
    }
    outb(0x64, 0xFE);
    for (;;) __asm__ volatile ("hlt");
}
