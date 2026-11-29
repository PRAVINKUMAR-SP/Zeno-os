#include "../include/kernel/bootinfo.h"
#include "arch/x86_64/gdt.h"
#include "arch/x86_64/idt.h"
#include "arch/x86_64/cpu.h"
#include "drivers/pic.h"
#include "drivers/keyboard.h"
#include "drivers/mouse.h"
#include "drivers/input.h"
#include "../drivers/timer/pit.h"
#include "../drivers/rtc/rtc.h"
#include "../drivers/pci/pci.h"
#include "../drivers/acpi/acpi.h"
#include "../drivers/storage/ata.h"
#include "../drivers/audio/audio.h"
#include "../drivers/network/net.h"
#include "../drivers/display/display.h"
#include "../drivers/camera/camera.h"
#include "memory/pmm.h"
#include "memory/heap.h"
#include "../filesystem/vfs/vfs.h"
#include "../filesystem/trash/trash.h"
#include "../security/auth.h"
#include "../system/zeno_sys.h"
#include "graphics/framebuffer.h"
#include "gui/desktop.h"
#include "../drivers/usb/usb.h"
#include "../drivers/power/battery.h"
#include "task/task.h"

void kmain(BootInfo* boot_info) {
    /* 1. Global Descriptor Table */
    gdt_init();

    /* 2. Programmable Interrupt Controller (Remap IRQ 0-15 -> INT 32-47) */
    pic_remap(32, 40);

    /* 3. Interrupt Descriptor Table (Set gates & handlers) */
    idt_init();

    /* 4. CPU Hardware Identification */
    cpu_init();

    /* 5. Programmable Interval Timer (250 Hz for responsive timekeeping) */
    pit_init(250);

    /* 7. Physical Memory Manager (UEFI memory map handoff) */
    pmm_init(boot_info);

    /* 8. Kernel Heap Allocator (4MB PMM-backed pool) */
    heap_init();

    /* 9. High-Performance Framebuffer & GUI Compositor */
    fb_init(boot_info);

    /* 10. Unified Input Subsystem (8042 PS/2 controller, Keyboard & Mouse) */
    input_init(fb_get_width(), fb_get_height());

    /* 11. PCI Hardware Bus Enumeration */
    pci_init();

    /* 12. ACPI Power Management & Hardware Tables */
    acpi_init(boot_info->acpi_rsdp_addr);

    /* 13. Storage Hardware (ATA PIO / IDE / AHCI detection) */
    storage_hw_init();

    /* 14. Audio Hardware (HDA / AC97 / PC Speaker) */
    audio_init();

    /* 15. Network Hardware (Intel e1000 Ethernet & Wi-Fi adapter scanner) */
    net_hw_init();

    /* 16. Display & Camera Hardware */
    display_hw_init(boot_info->framebuffer_base, boot_info->screen_width, boot_info->screen_height);
    camera_hw_init();

    /* 17. USB Host Controllers & Connected Devices */
    usb_init();

    /* 18. Power & Battery Subsystem */
    battery_init();

    /* 19. Task Scheduler & Multitasking Subsystem */
    task_init();

    /* 20. Virtual Filesystem & Trash Recycling Subsystem */
    vfs_init();
    trash_init();

    /* 21. Unified System Services & Notifications */
    zeno_sys_init();

    /* 22. Initialize Desktop Environment */
    desktop_init();

    /* 23. Initial Frame Render */
    desktop_render();

    /* 24. Enable CPU Interrupts (enables timer ticks and keyboard/mouse) */
    __asm__ volatile ("sti");

    /* 25. Audio Chime (safe after sti; kept disabled for whisper-quiet bare metal boot) */
    // audio_play_chime();

    /* 26. Interactive Kernel Event Loop */
    MouseState last_m = mouse_get_state();
    uint64_t last_clock_tick = pit_get_ms();

    for (;;) {
        int needs_render = 0;

        /* Direct Hardware Polling:
           Ensures keyboard scancodes and mouse packets sitting in port 0x60
           are immediately read and processed even if legacy PIC IRQ lines are quiet. */
        input_poll_hardware();

        /* Check Keyboard Input */
        while (keyboard_has_key()) {
            char c = keyboard_get_char();
            desktop_handle_key(c);
            needs_render = 1;
        }

        /* Check Mouse Input */
        MouseState m = mouse_get_state();
        if (m.x != last_m.x || m.y != last_m.y ||
            m.left_btn != last_m.left_btn || m.right_btn != last_m.right_btn) {
            desktop_update_mouse(m);
            last_m = m;
            needs_render = 1;
        }

        /* Periodic Timer Tick (every 500ms): live clock & notification expiry */
        uint64_t now = pit_get_ms();
        if (now - last_clock_tick >= 500) {
            last_clock_tick = now;
            task_tick(now);
            zeno_tick_notifications(now);
            if (desktop_get_os_state() == DESKTOP_ACTIVE) {
                needs_render = 1;
            }
        }

        if (needs_render) {
            desktop_render();
        }

        /* Low-latency spin pause prevents CPU lockup while maintaining responsiveness */
        for (int p = 0; p < 2000; p++) {
            __asm__ volatile ("pause");
        }
    }
}
