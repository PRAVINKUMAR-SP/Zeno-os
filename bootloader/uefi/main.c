#include "uefi/uefi.h"
#include "kernel/bootinfo.h"

/* Embedded kernel binary linked in from kernel_payload.S */
extern const uint8_t embedded_kernel_start[];
extern const uint8_t embedded_kernel_end[];

static EFI_GUID GOP_GUID = {
    0x9042a9de, 0x23dc, 0x4a38,
    {0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a}
};
static EFI_GUID LOADED_IMAGE_GUID = {
    0x5b1b31a1, 0x9562, 0x11d2,
    {0x8e, 0x3f, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}
};
static EFI_GUID SIMPLE_FS_GUID = {
    0x964e5b22, 0x6459, 0x11d2,
    {0x8e, 0x39, 0x00, 0xa0, 0xc9, 0x69, 0x72, 0x3b}
};
static EFI_GUID ACPI_20_GUID = {
    0x8868e871, 0xe4f1, 0x11d3,
    {0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}
};
static EFI_GUID ACPI_10_GUID = {
    0xeb9d2d30, 0x2d88, 0x11d3,
    {0x9a, 0x16, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d}
};

static EFI_GRAPHICS_OUTPUT_PROTOCOL* gop = 0;
static uint32_t screen_width = 0;
static uint32_t screen_height = 0;

/* Static memory map buffer so GetMemoryMap never dynamically allocates */
static uint8_t uefi_mmap_buf[32768];
static BootInfo boot_info;

static int guid_equal(const EFI_GUID* a, const EFI_GUID* b) {
    if (a->Data1 != b->Data1 || a->Data2 != b->Data2 || a->Data3 != b->Data3) return 0;
    for (int i = 0; i < 8; i++) {
        if (a->Data4[i] != b->Data4[i]) return 0;
    }
    return 1;
}

static void print_text(EFI_SYSTEM_TABLE* system, CHAR16* message) {
    if (system != 0 && system->ConOut != 0 && system->ConOut->OutputString != 0) {
        system->ConOut->OutputString(system->ConOut, message);
    }
}

static EFI_STATUS draw_rect(uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint8_t red, uint8_t green, uint8_t blue) {
    if (gop == 0 || gop->Blt == 0) return 1;
    if (x >= screen_width || y >= screen_height) return 1;
    if (width > screen_width - x) width = screen_width - x;
    if (height > screen_height - y) height = screen_height - y;

    EFI_GRAPHICS_OUTPUT_BLT_PIXEL pixel = { blue, green, red, 0 };
    return gop->Blt(gop, &pixel, 0, 0, 0, x, y, width, height, 0);
}

/* Draw Zeno~OS Purple (#C026D3) + Cyan (#00E5FF) boot splash */
static void draw_boot_screen(int progress) {
    if (screen_width == 0 || screen_height == 0) return;
    uint32_t width = screen_width;
    uint32_t height = screen_height;

    /* Obsidian Space Background (#090A14) */
    draw_rect(0, 0, width, height, 9, 10, 20);

    /* Dual-tone top accent line (Purple left -> Cyan right) */
    draw_rect(0, 0, width / 2, 4, 192, 38, 211);
    draw_rect(width / 2, 0, width - width / 2, 4, 0, 229, 255);

    /* Center splash surface card (#171827) */
    uint32_t panel_w = width > 720 ? 540 : width - 48;
    uint32_t panel_h = height > 340 ? 220 : height - 48;
    uint32_t panel_x = (width - panel_w) / 2;
    uint32_t panel_y = (height - panel_h) / 2;

    draw_rect(panel_x, panel_y, panel_w, panel_h, 23, 24, 39);
    draw_rect(panel_x, panel_y, panel_w / 2, 3, 192, 38, 211);
    draw_rect(panel_x + panel_w / 2, panel_y, panel_w - panel_w / 2, 3, 0, 229, 255);

    /* Stylized Planetary Orbital Z Emblem */
    uint32_t cx = width / 2;
    uint32_t cy = panel_y + 72;
    /* Outer purple ring frame */
    draw_rect(cx - 32, cy - 22, 64, 4, 192, 38, 211);
    draw_rect(cx - 32, cy + 18, 64, 4, 192, 38, 211);
    /* Glowing core */
    draw_rect(cx - 18, cy - 18, 36, 36, 15, 22, 44);
    /* Cyan Z bars */
    draw_rect(cx - 12, cy - 10, 24, 5, 0, 229, 255);
    draw_rect(cx + 2, cy - 5, 10, 5, 0, 229, 255);
    draw_rect(cx - 6, cy, 12, 5, 192, 38, 211);
    draw_rect(cx - 12, cy + 5, 10, 5, 0, 229, 255);
    draw_rect(cx - 12, cy + 10, 24, 5, 0, 229, 255);

    /* Progress Track & Gradient Bar */
    uint32_t bar_w = panel_w - 80;
    uint32_t bar_x = panel_x + 40;
    uint32_t bar_y = panel_y + panel_h - 42;
    draw_rect(bar_x, bar_y, bar_w, 8, 32, 34, 52);

    uint32_t cur_w = (bar_w * (uint32_t)progress) / 100;
    if (cur_w > bar_w) cur_w = bar_w;
    if (cur_w > 0) {
        uint32_t half = cur_w / 2;
        if (half > 0) draw_rect(bar_x, bar_y, half, 8, 192, 38, 211);
        if (cur_w > half) draw_rect(bar_x + half, bar_y, cur_w - half, 8, 0, 229, 255);
    }
}

static void draw_error_alert(void) {
    if (screen_width == 0 || screen_height == 0) return;
    uint32_t panel_w = screen_width > 720 ? 540 : screen_width - 48;
    uint32_t panel_h = screen_height > 340 ? 220 : screen_height - 48;
    uint32_t panel_x = (screen_width - panel_w) / 2;
    uint32_t panel_y = (screen_height - panel_h) / 2;
    draw_rect(panel_x + 40, panel_y + panel_h - 42, panel_w - 80, 8, 239, 68, 68);
}

static EFI_STATUS graphics_init(EFI_SYSTEM_TABLE* system) {
    if (system == 0 || system->BootServices == 0) return 1;
    EFI_STATUS status = system->BootServices->LocateProtocol(&GOP_GUID, 0, (void**)&gop);
    if (status != EFI_SUCCESS || gop == 0) return status;
    if (gop->Mode == 0 || gop->Mode->Info == 0) return 1;

    /* If firmware defaulted below 1024px wide, upgrade cleanly to best available <= 1920x1080 */
    if (gop->Mode->Info->HorizontalResolution < 1024 && gop->QueryMode != 0 && gop->SetMode != 0) {
        uint32_t best_mode = gop->Mode->Mode;
        uint32_t best_score = 0;
        for (uint32_t m = 0; m < gop->Mode->MaxMode; m++) {
            EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = 0;
            size_t info_sz = 0;
            if (gop->QueryMode(gop, m, &info_sz, &info) == EFI_SUCCESS && info != 0) {
                if (info->HorizontalResolution >= 1024 && info->HorizontalResolution <= 1920 &&
                    info->VerticalResolution >= 768 && info->VerticalResolution <= 1080 &&
                    (info->PixelFormat == 0 || info->PixelFormat == 1)) {
                    uint32_t score = info->HorizontalResolution * info->VerticalResolution;
                    if (info->HorizontalResolution == 1280 && info->VerticalResolution == 800) {
                        score += 10000000; /* Prefer 1280x800 crisp desktop default when available */
                    }
                    if (score > best_score) {
                        best_score = score;
                        best_mode = m;
                    }
                }
            }
        }
        if (best_mode != gop->Mode->Mode) {
            gop->SetMode(gop, best_mode);
        }
    }

    screen_width = gop->Mode->Info->HorizontalResolution;
    screen_height = gop->Mode->Info->VerticalResolution;
    return EFI_SUCCESS;
}

static void halt_cpu(void) {
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

static void memset_bytes(void* dest, uint8_t val, size_t count) {
    uint8_t* d = (uint8_t*)dest;
    for (size_t i = 0; i < count; i++) {
        d[i] = val;
    }
}

static uint64_t find_acpi_rsdp(EFI_SYSTEM_TABLE* st) {
    if (st == 0 || st->ConfigurationTable == 0) return 0;
    uint64_t fallback = 0;
    for (size_t i = 0; i < st->NumberOfTableEntries; i++) {
        if (guid_equal(&st->ConfigurationTable[i].VendorGuid, &ACPI_20_GUID)) {
            return (uint64_t)st->ConfigurationTable[i].VendorTable;
        }
        if (guid_equal(&st->ConfigurationTable[i].VendorGuid, &ACPI_10_GUID)) {
            fallback = (uint64_t)st->ConfigurationTable[i].VendorTable;
        }
    }
    return fallback;
}

/* Parse ELF64 from memory buffer */
static EFI_STATUS parse_elf_from_memory(
    const uint8_t* data,
    size_t size,
    EFI_BOOT_SERVICES* bs,
    uint64_t* kernel_entry_addr
) {
    if (size < sizeof(Elf64_Ehdr)) return 1;

    const Elf64_Ehdr* ehdr = (const Elf64_Ehdr*)data;

    if (ehdr->e_ident[0] != 0x7F || ehdr->e_ident[1] != 'E' ||
        ehdr->e_ident[2] != 'L'  || ehdr->e_ident[3] != 'F') {
        return 2;
    }
    if (ehdr->e_ident[4] != 2) return 3;    /* 64-bit */
    if (ehdr->e_machine != 0x3E) return 4;  /* x86_64 */

    *kernel_entry_addr = ehdr->e_entry;

    const uint8_t* ph_base = data + ehdr->e_phoff;
    for (uint16_t i = 0; i < ehdr->e_phnum; i++) {
        const Elf64_Phdr* phdr = (const Elf64_Phdr*)(ph_base + (uint64_t)i * ehdr->e_phentsize);

        if (phdr->p_type == PT_LOAD) {
            size_t pages = (phdr->p_memsz + 4095) / 4096;
            uint64_t target_addr = phdr->p_paddr;

            EFI_STATUS a_status = bs->AllocatePages(AllocateAddress, EfiLoaderData, pages, &target_addr);
            (void)a_status;

            if (phdr->p_filesz > 0 && phdr->p_offset + phdr->p_filesz <= size) {
                const uint8_t* src = data + phdr->p_offset;
                uint8_t* dst = (uint8_t*)phdr->p_paddr;
                for (size_t b = 0; b < phdr->p_filesz; b++) {
                    dst[b] = src[b];
                }
            }

            if (phdr->p_memsz > phdr->p_filesz) {
                size_t bss_size = phdr->p_memsz - phdr->p_filesz;
                memset_bytes((void*)(phdr->p_paddr + phdr->p_filesz), 0, bss_size);
            }
        }
    }

    return EFI_SUCCESS;
}

static void populate_boot_info(EFI_SYSTEM_TABLE* st) {
    boot_info.framebuffer_base    = gop->Mode->FrameBufferBase;
    boot_info.framebuffer_size    = gop->Mode->FrameBufferSize;
    boot_info.screen_width        = gop->Mode->Info->HorizontalResolution;
    boot_info.screen_height       = gop->Mode->Info->VerticalResolution;
    boot_info.pixels_per_scanline = gop->Mode->Info->PixelsPerScanLine;
    boot_info.pixel_format        = gop->Mode->Info->PixelFormat;
    boot_info.acpi_rsdp_addr      = find_acpi_rsdp(st);
    boot_info.firmware_revision   = st->FirmwareRevision;

    /* Copy FirmwareVendor CHAR16 -> ASCII */
    int v = 0;
    if (st->FirmwareVendor != 0) {
        while (st->FirmwareVendor[v] != 0 && v < 30) {
            CHAR16 ch = st->FirmwareVendor[v];
            boot_info.firmware_vendor[v] = (ch >= 32 && ch <= 126) ? (char)ch : '?';
            v++;
        }
    }
    boot_info.firmware_vendor[v] = 0;
}

static EFI_STATUS load_kernel(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable, uint64_t* kernel_entry_addr) {
    EFI_BOOT_SERVICES* bs = SystemTable->BootServices;

    /* 1. Embedded kernel payload first */
    size_t embedded_size = (size_t)(embedded_kernel_end - embedded_kernel_start);
    if (embedded_size >= sizeof(Elf64_Ehdr)) {
        draw_boot_screen(45);
        EFI_STATUS em_status = parse_elf_from_memory(embedded_kernel_start, embedded_size, bs, kernel_entry_addr);
        if (em_status == EFI_SUCCESS && *kernel_entry_addr != 0) {
            draw_boot_screen(85);
            populate_boot_info(SystemTable);
            draw_boot_screen(100);
            return EFI_SUCCESS;
        }
    }

    /* 2. Disk fallback */
    EFI_LOADED_IMAGE_PROTOCOL* loaded_image = 0;
    EFI_STATUS status = bs->HandleProtocol(ImageHandle, &LOADED_IMAGE_GUID, (void**)&loaded_image);
    if (status != EFI_SUCCESS || loaded_image == 0) return status;

    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL* fs = 0;
    status = bs->HandleProtocol(loaded_image->DeviceHandle, &SIMPLE_FS_GUID, (void**)&fs);
    if (status != EFI_SUCCESS || fs == 0) {
        status = bs->LocateProtocol(&SIMPLE_FS_GUID, 0, (void**)&fs);
        if (status != EFI_SUCCESS || fs == 0) return status;
    }

    EFI_FILE_PROTOCOL* root = 0;
    status = fs->OpenVolume(fs, &root);
    if (status != EFI_SUCCESS || root == 0) return status;

    EFI_FILE_PROTOCOL* kernel_file = 0;
    static CHAR16 kernel_name[] = {'k','e','r','n','e','l','.','e','l','f',0};
    status = root->Open(root, &kernel_file, kernel_name, EFI_FILE_MODE_READ, 0);
    if (status != EFI_SUCCESS || kernel_file == 0) {
        static CHAR16 fallback_name[] = {'\\','E','F','I','\\','B','O','O','T','\\','k','e','r','n','e','l','.','e','l','f',0};
        status = root->Open(root, &kernel_file, fallback_name, EFI_FILE_MODE_READ, 0);
        if (status != EFI_SUCCESS || kernel_file == 0) return status;
    }

    draw_boot_screen(55);
    Elf64_Ehdr ehdr;
    size_t ehdr_size = sizeof(Elf64_Ehdr);
    status = kernel_file->Read(kernel_file, &ehdr_size, &ehdr);
    if (status != EFI_SUCCESS || ehdr_size != sizeof(Elf64_Ehdr)) return 1;
    if (ehdr.e_ident[0] != 0x7F || ehdr.e_ident[1] != 'E' || ehdr.e_ident[2] != 'L' || ehdr.e_ident[3] != 'F') return 2;
    if (ehdr.e_ident[4] != 2 || ehdr.e_machine != 0x3E) return 3;

    *kernel_entry_addr = ehdr.e_entry;
    for (uint16_t i = 0; i < ehdr.e_phnum; i++) {
        kernel_file->SetPosition(kernel_file, ehdr.e_phoff + (uint64_t)i * ehdr.e_phentsize);
        Elf64_Phdr phdr;
        size_t phdr_size = sizeof(Elf64_Phdr);
        kernel_file->Read(kernel_file, &phdr_size, &phdr);
        if (phdr.p_type == PT_LOAD) {
            size_t pages = (phdr.p_memsz + 4095) / 4096;
            uint64_t target_addr = phdr.p_paddr;
            bs->AllocatePages(AllocateAddress, EfiLoaderData, pages, &target_addr);
            kernel_file->SetPosition(kernel_file, phdr.p_offset);
            size_t read_bytes = phdr.p_filesz;
            if (read_bytes > 0) kernel_file->Read(kernel_file, &read_bytes, (void*)phdr.p_paddr);
            if (phdr.p_memsz > phdr.p_filesz) {
                memset_bytes((void*)(phdr.p_paddr + phdr.p_filesz), 0, phdr.p_memsz - phdr.p_filesz);
            }
        }
    }
    kernel_file->Close(kernel_file);
    root->Close(root);
    populate_boot_info(SystemTable);
    draw_boot_screen(100);
    return EFI_SUCCESS;
}

static void capture_mmap_and_exit_bs(EFI_HANDLE ImageHandle, EFI_BOOT_SERVICES* bs) {
    if (bs->GetMemoryMap == 0) return;

    for (int attempt = 0; attempt < 4; attempt++) {
        size_t mmap_size = sizeof(uefi_mmap_buf);
        size_t map_key = 0;
        size_t desc_size = 0;
        uint32_t desc_ver = 0;

        EFI_STATUS status = bs->GetMemoryMap(
            &mmap_size,
            (EFI_MEMORY_DESCRIPTOR*)uefi_mmap_buf,
            &map_key,
            &desc_size,
            &desc_ver
        );
        if (status != EFI_SUCCESS || desc_size == 0) continue;

        /* Populate clean coalesced BootInfo physical RAM summary */
        boot_info.memory_map                 = uefi_mmap_buf;
        boot_info.memory_map_size            = mmap_size;
        boot_info.memory_map_descriptor_size = desc_size;
        boot_info.total_memory_bytes         = 0;
        boot_info.usable_memory_bytes        = 0;
        boot_info.mem_range_count            = 0;

        for (size_t offset = 0; offset + desc_size <= mmap_size; offset += desc_size) {
            EFI_MEMORY_DESCRIPTOR* d = (EFI_MEMORY_DESCRIPTOR*)(uefi_mmap_buf + offset);
            uint64_t len = d->NumberOfPages * 4096ULL;
            if (len == 0) continue;

            uint32_t btype = BOOT_MEM_RESERVED;
            if (d->Type == EfiConventionalMemory || d->Type == EfiBootServicesCode || d->Type == EfiBootServicesData) {
                btype = BOOT_MEM_USABLE;
                boot_info.usable_memory_bytes += len;
                boot_info.total_memory_bytes  += len;
            } else if (d->Type == EfiLoaderCode || d->Type == EfiLoaderData ||
                       d->Type == EfiACPIReclaimMemory || d->Type == EfiACPIMemoryNVS ||
                       d->Type == EfiRuntimeServicesCode || d->Type == EfiRuntimeServicesData) {
                btype = (d->Type == EfiACPIReclaimMemory) ? BOOT_MEM_ACPI_RECLAIMABLE : BOOT_MEM_RESERVED;
                boot_info.total_memory_bytes += len;
            }

            if (boot_info.mem_range_count > 0 &&
                boot_info.mem_ranges[boot_info.mem_range_count - 1].type == btype &&
                boot_info.mem_ranges[boot_info.mem_range_count - 1].base +
                boot_info.mem_ranges[boot_info.mem_range_count - 1].length == d->PhysicalStart) {
                boot_info.mem_ranges[boot_info.mem_range_count - 1].length += len;
            } else if (boot_info.mem_range_count < MAX_BOOT_MEM_RANGES) {
                BootMemRange* r = &boot_info.mem_ranges[boot_info.mem_range_count++];
                r->base   = d->PhysicalStart;
                r->length = len;
                r->type   = btype;
                r->pad    = 0;
            }
        }

        if (bs->ExitBootServices != 0) {
            EFI_STATUS ex = bs->ExitBootServices(ImageHandle, map_key);
            if (ex == EFI_SUCCESS) {
                boot_info.uefi_exited = 1;
                return;
            }
        } else {
            return;
        }
    }
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable) {
    if (SystemTable == 0) return 1;

    if (SystemTable->BootServices != 0 && SystemTable->BootServices->SetWatchdogTimer != 0) {
        SystemTable->BootServices->SetWatchdogTimer(0, 0, 0, 0);
    }

    graphics_init(SystemTable);
    draw_boot_screen(15);

    memset_bytes(&boot_info, 0, sizeof(BootInfo));
    uint64_t kernel_entry = 0;

    EFI_STATUS status = load_kernel(ImageHandle, SystemTable, &kernel_entry);
    if (status != EFI_SUCCESS || kernel_entry == 0) {
        draw_error_alert();
        static CHAR16 err[] = {'Z','E','N','O',' ','B','O','O','T',' ','E','R','R','\r','\n',0};
        print_text(SystemTable, err);
        halt_cpu();
    }

    /* Capture UEFI physical memory map and cleanly exit Boot Services */
    capture_mmap_and_exit_bs(ImageHandle, SystemTable->BootServices);

    /* Jump to 64-bit Long Mode Kernel */
    typedef void (*KernelFunc)(BootInfo*);
    KernelFunc entry_func = (KernelFunc)kernel_entry;
    entry_func(&boot_info);

    halt_cpu();
    return EFI_SUCCESS;
}
