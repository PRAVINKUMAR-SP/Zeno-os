#include "uefi/uefi.h"

/* Graphics Output Protocol GUID */
static EFI_GUID GOP_GUID = {
    0x9042a9de, 0x23dc, 0x4a38,
    {0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a}
};

static EFI_GRAPHICS_OUTPUT_PROTOCOL* gop = 0;
static uint32_t screen_width = 0;
static uint32_t screen_height = 0;

/* UEFI text output */
static void print_text(
    EFI_SYSTEM_TABLE* system,
    CHAR16* message
) {
    if (system != 0 && system->ConOut != 0 && system->ConOut->OutputString != 0) {
        system->ConOut->OutputString( system->ConOut, message );
    }
}

/* Draw rectangle using GOP */
static EFI_STATUS draw_rect(
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height,
    uint8_t red,
    uint8_t green,
    uint8_t blue
) {
    if (gop == 0 || gop->Blt == 0) return 1;
    if (x >= screen_width || y >= screen_height) return 1;
    if (width > screen_width - x) width = screen_width - x;
    if (height > screen_height - y) height = screen_height - y;

    EFI_GRAPHICS_OUTPUT_BLT_PIXEL pixel = { blue, green, red, 0 };

    return gop->Blt(
        gop,
        &pixel,
        0, /* EfiBltVideoFill */
        0, 0,
        x, y,
        width, height,
        0
    );
}

/* Initialize UEFI graphics */
static EFI_STATUS graphics_init( EFI_SYSTEM_TABLE* system ) {
    if (system == 0 || system->BootServices == 0) return 1;

    EFI_STATUS status = system->BootServices->LocateProtocol(
        &GOP_GUID,
        0,
        (void**)&gop
    );

    if (status != EFI_SUCCESS || gop == 0) return status;
    if (gop->Mode == 0 || gop->Mode->Info == 0) return 1;

    screen_width = gop->Mode->Info->HorizontalResolution;
    screen_height = gop->Mode->Info->VerticalResolution;

    return EFI_SUCCESS;
}

/* Draw Zeno boot screen */
static void draw_boot_screen(void) {
    uint32_t width = screen_width;
    uint32_t height = screen_height;

    /* Dark background */
    draw_rect( 0, 0, width, height, 7, 17, 31 );

    /* Blue top strip */
    draw_rect( 0, 0, width, 7, 37, 99, 235 );

    /* Center panel */
    uint32_t panel_width = width > 840 ? 760 : width - 40;
    uint32_t panel_height = height > 320 ? 260 : height - 40;
    uint32_t panel_x = (width - panel_width) / 2;
    uint32_t panel_y = (height - panel_height) / 2;

    draw_rect( panel_x, panel_y, panel_width, panel_height, 13, 29, 48 );

    /* Panel top accent */
    draw_rect( panel_x, panel_y, panel_width, 3, 37, 99, 235 );

    /* Logo block */
    draw_rect( panel_x + 32, panel_y + 38, 48, 48, 37, 99, 235 );

    /* Progress background */
    draw_rect(
        panel_x + 32,
        panel_y + panel_height - 48,
        panel_width - 64,
        6,
        40, 55, 75
    );

    /* Initial progress indicator */
    draw_rect(
        panel_x + 32,
        panel_y + panel_height - 48,
        (panel_width - 64) / 3,
        6,
        37, 99, 235
    );
}

/* Halt CPU safely for this bootloader demo */
static void halt_cpu(void) {
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

/* UEFI application entry point */
EFI_STATUS EFIAPI efi_main(
    EFI_HANDLE ImageHandle,
    EFI_SYSTEM_TABLE* SystemTable
) {
    (void)ImageHandle;

    if (SystemTable == 0) return 1;

    /* Disable firmware watchdog */
    if (SystemTable->BootServices != 0 && SystemTable->BootServices->SetWatchdogTimer != 0) {
        SystemTable->BootServices->SetWatchdogTimer( 0, 0, 0, 0 );
    }

    /* Initialize GOP */
    EFI_STATUS status = graphics_init(SystemTable);
    if (status != EFI_SUCCESS) {
        static CHAR16 error[] = {
            'Z','E','N','O','~','O','S',
            ' ','G','O','P',' ','E','R','R','O','R',
            '\r','\n',0
        };
        print_text(SystemTable, error);
        halt_cpu();
    }

    /* Render boot screen */
    draw_boot_screen();

    /* Display boot information */
    static CHAR16 message[] = {
        '\r','\n',
        'Z','E','N','O','~','O','S',
        ' ','B','O','O','T','L','O','A','D','E','R',
        '\r','\n',
        'U','E','F','I',' ','I','N','I','T','I','A','L','I','Z','E','D',
        '\r','\n',
        'G','O','P',' ','G','R','A','P','H','I','C','S',' ',
        'R','E','A','D','Y',
        '\r','\n',
        'X','8','6','_','6','4',' ',
        'A','R','C','H','I','T','E','C','T','U','R','E',
        '\r','\n',
        'Z','E','N','O','~','O','S',' ',
        'B','O','O','T','L','O','A','D','E','R',' ',
        'R','U','N','N','I','N','G',
        '\r','\n',0
    };
    print_text(SystemTable, message);

    /* Keep bootloader alive */
    halt_cpu();

    return EFI_SUCCESS;
}
