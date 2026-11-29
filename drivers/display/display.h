#ifndef ZENO_DISPLAY_H
#define ZENO_DISPLAY_H

#include <stdint.h>

typedef struct {
    int         gpu_found;
    uint16_t    vendor_id;
    uint16_t    device_id;
    const char* gpu_name;
    uint64_t    vram_base;
    uint32_t    width;
    uint32_t    height;
    int         software_brightness; /* Software luminance scaling (not ACPI HW backlight) */
    int         hw_backlight_available;
    int         high_contrast;
} DisplayState;

void display_hw_init(uint64_t fb_base, uint32_t w, uint32_t h);
const DisplayState* display_get_state(void);
void display_set_brightness(int pct);
void display_set_high_contrast(int enabled);

#endif
