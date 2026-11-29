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

static EFI_GRAPHICS_OUTPUT_PROTOCOL* gop = 0;
static uint32_t screen_width = 0;
static uint32_t screen_height = 0;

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

static void draw_boot_screen(int progress) {
    if (screen_width == 0 || screen_height == 0) return;
    uint32_t width = screen_width;
    uint32_t height = screen_height;

    /* Dark background */
    draw_rect(0, 0, width, height, 7, 13, 25);

    /* Blue top strip */
    draw_rect(0, 0, width, 4, 37, 99, 235);

    /* Center panel */
    uint32_t panel_width = width > 840 ? 680 : width - 40;
    uint32_t panel_height = height > 320 ? 240 : height - 40;
    uint32_t panel_x = (width - panel_width) / 2;
    uint32_t panel_y = (height - panel_height) / 2;

    draw_rect(panel_x, panel_y, panel_width, panel_height, 15, 23, 42);
    draw_rect(panel_x, panel_y, panel_width, 2, 37, 99, 235);

    /* Logo block */
    draw_rect(panel_x + 32, panel_y + 36, 48, 48, 37, 99, 235);

    /* Progress bar track */
    uint32_t bar_w = panel_width - 64;
    draw_rect(panel_x + 32, panel_y + panel_height - 36, bar_w, 6, 30, 41, 59);

    /* Progress indicator */
    uint32_t cur_w = (bar_w * progress) / 100;
    if (cur_w > bar_w) cur_w = bar_w;
    draw_rect(panel_x + 32, panel_y + panel_height - 36, cur_w, 6, 37, 99, 235);
}

static void draw_error_alert(void) {
    if (screen_width == 0 || screen_height == 0) return;
    uint32_t panel_width = screen_width > 840 ? 680 : screen_width - 40;
    uint32_t panel_height = screen_height > 320 ? 240 : screen_height - 40;
    uint32_t panel_x = (screen_width - panel_width) / 2;
    uint32_t panel_y = (screen_height - panel_height) / 2;

    /* Red alert bar inside the panel */
    draw_rect(panel_x + 32, panel_y + panel_height - 36, panel_width - 64, 6, 239, 68, 68);
    draw_rect(panel_x + 32, panel_y + 36, 48, 48, 239, 68, 68);
}

static EFI_STATUS graphics_init(EFI_SYSTEM_TABLE* system) {
    if (system == 0 || system->BootServices == 0) return 1;
    EFI_STATUS status = system->BootServices->LocateProtocol(&GOP_GUID, 0, (void**)&gop);
    if (status != EFI_SUCCESS || gop == 0) return status;
    if (gop->Mode == 0 || gop->Mode->Info == 0) return 1;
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

    /* Process all program headers */
    const uint8_t* ph_base = data + ehdr->e_phoff;
    for (uint16_t i = 0; i < ehdr->e_phnum; i++) {
        const Elf64_Phdr* phdr = (const Elf64_Phdr*)(ph_base + (uint64_t)i * ehdr->e_phentsize);

        if (phdr->p_type == PT_LOAD) {
            size_t pages = (phdr->p_memsz + 4095) / 4096;
            uint64_t target_addr = phdr->p_paddr;

            EFI_STATUS a_status = bs->AllocatePages(AllocateAddress, EfiLoaderData, pages, &target_addr);
            (void)a_status;

            /* Copy segment bytes */
            if (phdr->p_filesz > 0 && phdr->p_offset + phdr->p_filesz <= size) {
                const uint8_t* src = data + phdr->p_offset;
                uint8_t* dst = (uint8_t*)phdr->p_paddr;
                for (size_t b = 0; b < phdr->p_filesz; b++) {
                    dst[b] = src[b];
                }
            }

            /* Zero out BSS */
            if (phdr->p_memsz > phdr->p_filesz) {
                size_t bss_size = phdr->p_memsz - phdr->p_filesz;
                memset_bytes((void*)(phdr->p_paddr + phdr->p_filesz), 0, bss_size);
            }
        }
    }

    return EFI_SUCCESS;
}

/* Load ELF64 Kernel (Embedded payload primary, filesystem secondary) */
static EFI_STATUS load_kernel(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable, BootInfo* boot_info, uint64_t* kernel_entry_addr) {
    EFI_BOOT_SERVICES* bs = SystemTable->BootServices;

    /* 1. Try embedded kernel payload first (instant, 100% reliable across all hardware) */
    size_t embedded_size = (size_t)(embedded_kernel_end - embedded_kernel_start);
    if (embedded_size >= sizeof(Elf64_Ehdr)) {
        draw_boot_screen(35);
        EFI_STATUS em_status = parse_elf_from_memory(embedded_kernel_start, embedded_size, bs, kernel_entry_addr);
        if (em_status == EFI_SUCCESS && *kernel_entry_addr != 0) {
            draw_boot_screen(80);

            boot_info->framebuffer_base = gop->Mode->FrameBufferBase;
            boot_info->framebuffer_size = gop->Mode->FrameBufferSize;
            boot_info->screen_width = gop->Mode->Info->HorizontalResolution;
            boot_info->screen_height = gop->Mode->Info->VerticalResolution;
            boot_info->pixels_per_scanline = gop->Mode->Info->PixelsPerScanLine;
            boot_info->pixel_format = gop->Mode->Info->PixelFormat;

            draw_boot_screen(100);
            return EFI_SUCCESS;
        }
    }

    /* 2. Fallback: Try loading from disk if embedded payload is empty */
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

    draw_boot_screen(50);

    Elf64_Ehdr ehdr;
    size_t ehdr_size = sizeof(Elf64_Ehdr);
    status = kernel_file->Read(kernel_file, &ehdr_size, &ehdr);
    if (status != EFI_SUCCESS || ehdr_size != sizeof(Elf64_Ehdr)) return 1;

    if (ehdr.e_ident[0] != 0x7F || ehdr.e_ident[1] != 'E' || ehdr.e_ident[2] != 'L' || ehdr.e_ident[3] != 'F') return 2;
    if (ehdr.e_ident[4] != 2) return 3;
    if (ehdr.e_machine != 0x3E) return 4;

    *kernel_entry_addr = ehdr.e_entry;

    draw_boot_screen(70);

    for (uint16_t i = 0; i < ehdr.e_phnum; i++) {
        uint64_t phdr_pos = ehdr.e_phoff + (uint64_t)i * ehdr.e_phentsize;
        kernel_file->SetPosition(kernel_file, phdr_pos);

        Elf64_Phdr phdr;
        size_t phdr_size = sizeof(Elf64_Phdr);
        kernel_file->Read(kernel_file, &phdr_size, &phdr);

        if (phdr.p_type == PT_LOAD) {
            size_t pages = (phdr.p_memsz + 4095) / 4096;
            uint64_t target_addr = phdr.p_paddr;

            EFI_STATUS a_status = bs->AllocatePages(AllocateAddress, EfiLoaderData, pages, &target_addr);
            (void)a_status;

            kernel_file->SetPosition(kernel_file, phdr.p_offset);
            size_t read_bytes = phdr.p_filesz;
            if (read_bytes > 0) {
                kernel_file->Read(kernel_file, &read_bytes, (void*)phdr.p_paddr);
            }

            if (phdr.p_memsz > phdr.p_filesz) {
                size_t bss_size = phdr.p_memsz - phdr.p_filesz;
                memset_bytes((void*)(phdr.p_paddr + phdr.p_filesz), 0, bss_size);
            }
        }
    }

    kernel_file->Close(kernel_file);
    root->Close(root);

    boot_info->framebuffer_base = gop->Mode->FrameBufferBase;
    boot_info->framebuffer_size = gop->Mode->FrameBufferSize;
    boot_info->screen_width = gop->Mode->Info->HorizontalResolution;
    boot_info->screen_height = gop->Mode->Info->VerticalResolution;
    boot_info->pixels_per_scanline = gop->Mode->Info->PixelsPerScanLine;
    boot_info->pixel_format = gop->Mode->Info->PixelFormat;

    draw_boot_screen(100);

    return EFI_SUCCESS;
}

EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE* SystemTable) {
    if (SystemTable == 0) return 1;

    if (SystemTable->BootServices != 0 && SystemTable->BootServices->SetWatchdogTimer != 0) {
        SystemTable->BootServices->SetWatchdogTimer(0, 0, 0, 0);
    }

    graphics_init(SystemTable);
    draw_boot_screen(15);

    static BootInfo boot_info;
    memset_bytes(&boot_info, 0, sizeof(BootInfo));
    uint64_t kernel_entry = 0;

    EFI_STATUS status = load_kernel(ImageHandle, SystemTable, &boot_info, &kernel_entry);
    if (status != EFI_SUCCESS || kernel_entry == 0) {
        draw_error_alert();
        static CHAR16 err[] = {'E','R','R','O','R','\r','\n',0};
        print_text(SystemTable, err);
        halt_cpu();
    }

    /* Jump to 64-bit Kernel */
    typedef void (*KernelFunc)(BootInfo*);
    KernelFunc entry_func = (KernelFunc)kernel_entry;
    entry_func(&boot_info);

    halt_cpu();
    return EFI_SUCCESS;
}
