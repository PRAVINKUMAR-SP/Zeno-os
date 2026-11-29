#include "../include/kernel/bootinfo.h"
#include "arch/x86_64/gdt.h"
#include "arch/x86_64/idt.h"
#include "drivers/pic.h"
#include "drivers/keyboard.h"
#include "drivers/mouse.h"
#include "memory/pmm.h"
#include "memory/heap.h"
#include "graphics/framebuffer.h"
#include "gui/desktop.h"

void kmain(BootInfo* boot_info) {
    /* 1. Global Descriptor Table */
    gdt_init();

    /* 2. Programmable Interrupt Controller */
    pic_remap(32, 40);

    /* 3. Interrupt Descriptor Table */
    idt_init();

    /* 4. Physical Memory Manager */
    pmm_init(boot_info);

    /* 5. Kernel Heap Allocator */
    heap_init();

    /* 6. High-Performance Framebuffer & GUI */
    fb_init(boot_info);

    /* 7. Input Drivers */
    keyboard_init();
    mouse_init(fb_get_width(), fb_get_height());

    /* 8. Initialize Desktop Environment */
    desktop_init();

    /* 9. Initial Frame Render */
    desktop_render();

    /* 10. Enable CPU Interrupts */
    __asm__ volatile ("sti");

    /* 11. Interactive Kernel Event Loop */
    MouseState last_m = mouse_get_state();
    for (;;) {
        int needs_render = 0;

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

        if (needs_render) {
            desktop_render();
        }

        __asm__ volatile ("hlt");
    }
}
