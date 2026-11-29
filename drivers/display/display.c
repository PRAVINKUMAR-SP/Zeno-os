#include "display.h"
#include "../pci/pci.h"

static DisplayState g_disp;

void display_hw_init(uint64_t fb_base, uint32_t w, uint32_t h) {
    g_disp.gpu_found              = 0;
    g_disp.vendor_id              = 0;
    g_disp.device_id              = 0;
    g_disp.gpu_name               = "UEFI GOP Linear Framebuffer";
    g_disp.vram_base              = fb_base;
    g_disp.width                  = w;
    g_disp.height                 = h;
    g_disp.software_brightness    = 100;
    g_disp.hw_backlight_available = 0;
    g_disp.high_contrast          = 0;

    int count = pci_get_device_count();
    for (int i = 0; i < count; i++) {
        const PciDevice* p = pci_get_device(i);
        if (p && p->class_code == 0x03) {
            g_disp.gpu_found = 1;
            g_disp.vendor_id = p->vendor_id;
            g_disp.device_id = p->device_id;
            g_disp.gpu_name  = pci_vendor_name(p->vendor_id);
            break;
        }
    }
}

const DisplayState* display_get_state(void) {
    return &g_disp;
}

void display_set_brightness(int pct) {
    if (pct < 20) pct = 20;
    if (pct > 100) pct = 100;
    g_disp.software_brightness = pct;
}

void display_set_high_contrast(int enabled) {
    g_disp.high_contrast = enabled ? 1 : 0;
}
