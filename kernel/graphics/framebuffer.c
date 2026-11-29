#include "framebuffer.h"
#include "../memory/heap.h"
#include "../memory/pmm.h"

static uint32_t* front_buffer = 0;
static uint32_t* back_buffer = 0;
static int screen_w = 1280;
static int screen_h = 800;
static int scanline_pitch = 1280;
static int is_bgr = 0;

Theme current_theme;

static const Theme themes[3] = {
    {
        .name = "Zeno Midnight",
        .bg_dark = RGB(7, 13, 25),
        .card_bg = RGB(15, 23, 42),
        .card_border = RGB(30, 41, 59),
        .accent = RGB(37, 99, 235),
        .accent_glow = RGB(96, 165, 250),
        .text_primary = RGB(248, 250, 252),
        .text_secondary = RGB(203, 213, 225),
        .text_muted = RGB(100, 116, 139),
        .dock_bg = RGB(15, 23, 42)
    },
    {
        .name = "Cyber Obsidian",
        .bg_dark = RGB(12, 7, 20),
        .card_bg = RGB(26, 16, 42),
        .card_border = RGB(46, 30, 72),
        .accent = RGB(6, 182, 212),
        .accent_glow = RGB(168, 85, 247),
        .text_primary = RGB(255, 255, 255),
        .text_secondary = RGB(216, 180, 254),
        .text_muted = RGB(126, 96, 164),
        .dock_bg = RGB(26, 16, 42)
    },
    {
        .name = "Emerald Matrix",
        .bg_dark = RGB(5, 20, 16),
        .card_bg = RGB(13, 40, 32),
        .card_border = RGB(20, 60, 48),
        .accent = RGB(16, 185, 129),
        .accent_glow = RGB(52, 211, 153),
        .text_primary = RGB(240, 253, 244),
        .text_secondary = RGB(167, 243, 208),
        .text_muted = RGB(52, 120, 96),
        .dock_bg = RGB(13, 40, 32)
    }
};

void fb_set_theme(int theme_id) {
    if (theme_id >= 0 && theme_id < 3) {
        current_theme = themes[theme_id];
    }
}

void fb_init(BootInfo* boot_info) {
    front_buffer = (uint32_t*)boot_info->framebuffer_base;
    screen_w = (int)boot_info->screen_width;
    screen_h = (int)boot_info->screen_height;
    scanline_pitch = (int)boot_info->pixels_per_scanline;
    /* In x86 little-endian memory, 0x00RRGGBB has B at byte 0 and R at byte 2.
       This already directly matches PixelBlueGreenRedReserved8BitPerColor (format 1).
       Only PixelRedGreenBlueReserved8BitPerColor (format 0) requires swapping R and B. */
    is_bgr = (boot_info->pixel_format == 0);

    current_theme = themes[0]; /* Default Zeno Midnight */

    /* Allocate back buffer using PMM physical pages above 4MB */
    size_t buffer_size = (size_t)screen_w * (size_t)screen_h * sizeof(uint32_t);
    size_t pages_needed = (buffer_size + 4095) / 4096;
    back_buffer = (uint32_t*)pmm_alloc_pages(pages_needed);
    if (back_buffer == 0) {
        /* Fallback: render directly to front buffer */
        back_buffer = front_buffer;
    } else {
        /* Clear back buffer */
        for (size_t i = 0; i < (size_t)(screen_w * screen_h); i++) {
            back_buffer[i] = current_theme.bg_dark;
        }
    }
}

int fb_get_width(void) { return screen_w; }
int fb_get_height(void) { return screen_h; }

void fb_clear(uint32_t color) {
    for (int y = 0; y < screen_h; y++) {
        for (int x = 0; x < screen_w; x++) {
            back_buffer[y * screen_w + x] = color;
        }
    }
}

void fb_put_pixel(int x, int y, uint32_t color) {
    if (x < 0 || x >= screen_w || y < 0 || y >= screen_h) return;
    back_buffer[y * screen_w + x] = color;
}

uint32_t fb_get_pixel(int x, int y) {
    if (x < 0 || x >= screen_w || y < 0 || y >= screen_h) return 0;
    return back_buffer[y * screen_w + x];
}

void fb_draw_rect(int x, int y, int w, int h, uint32_t color) {
    if (x >= screen_w || y >= screen_h) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > screen_w) w = screen_w - x;
    if (y + h > screen_h) h = screen_h - y;
    if (w <= 0 || h <= 0) return;

    for (int j = y; j < y + h; j++) {
        uint32_t* row = &back_buffer[j * screen_w + x];
        for (int i = 0; i < w; i++) {
            row[i] = color;
        }
    }
}

void fb_draw_rect_outline(int x, int y, int w, int h, uint32_t color, int thickness) {
    fb_draw_rect(x, y, w, thickness, color);
    fb_draw_rect(x, y + h - thickness, w, thickness, color);
    fb_draw_rect(x, y, thickness, h, color);
    fb_draw_rect(x + w - thickness, y, thickness, h, color);
}

void fb_draw_rounded_rect(int x, int y, int w, int h, int radius, uint32_t color) {
    (void)radius;
    fb_draw_rect(x + 2, y, w - 4, h, color);
    fb_draw_rect(x, y + 2, 2, h - 4, color);
    fb_draw_rect(x + w - 2, y + 2, 2, h - 4, color);
}

void fb_draw_gradient_v(int x, int y, int w, int h, uint32_t top, uint32_t bot) {
    if (x >= screen_w || y >= screen_h || w <= 0 || h <= 0) return;
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > screen_w) w = screen_w - x;
    if (y + h > screen_h) h = screen_h - y;

    int r1 = (top >> 16) & 0xFF, g1 = (top >> 8) & 0xFF, b1 = top & 0xFF;
    int r2 = (bot >> 16) & 0xFF, g2 = (bot >> 8) & 0xFF, b2 = bot & 0xFF;

    for (int j = 0; j < h; j++) {
        int r = r1 + ((r2 - r1) * j) / h;
        int g = g1 + ((g2 - g1) * j) / h;
        int b = b1 + ((b2 - b1) * j) / h;
        uint32_t color = RGB(r, g, b);

        uint32_t* row = &back_buffer[(y + j) * screen_w + x];
        for (int i = 0; i < w; i++) {
            row[i] = color;
        }
    }
}

void fb_draw_char(int x, int y, char c, uint32_t fg, uint32_t bg) {
    if (c < 32 || c > 126) c = ' ';
    const uint8_t* glyph = font_8x16[(int)c - 32];

    for (int row = 0; row < 16; row++) {
        int py = y + row;
        if (py < 0 || py >= screen_h) continue;

        uint8_t line = glyph[row];
        for (int col = 0; col < 8; col++) {
            int px = x + col;
            if (px < 0 || px >= screen_w) continue;

            if (line & (0x80 >> col)) {
                back_buffer[py * screen_w + px] = fg;
            } else if (bg != 0) {
                back_buffer[py * screen_w + px] = bg;
            }
        }
    }
}

void fb_draw_string(int x, int y, const char* str, uint32_t fg) {
    int cur_x = x;
    while (*str) {
        if (*str == '\n') {
            y += 18;
            cur_x = x;
        } else {
            fb_draw_char(cur_x, y, *str, fg, 0);
            cur_x += 8;
        }
        str++;
    }
}

void fb_draw_string_bg(int x, int y, const char* str, uint32_t fg, uint32_t bg) {
    int cur_x = x;
    while (*str) {
        if (*str == '\n') {
            y += 18;
            cur_x = x;
        } else {
            fb_draw_char(cur_x, y, *str, fg, bg);
            cur_x += 8;
        }
        str++;
    }
}

void fb_draw_icon_24(int x, int y, const uint32_t icon[24][24]) {
    for (int j = 0; j < 24; j++) {
        int py = y + j;
        if (py < 0 || py >= screen_h) continue;
        for (int i = 0; i < 24; i++) {
            int px = x + i;
            if (px < 0 || px >= screen_w) continue;
            uint32_t color = icon[j][i];
            if (color != ICON_TRANSPARENT) {
                back_buffer[py * screen_w + px] = color;
            }
        }
    }
}

void fb_draw_icon_16(int x, int y, const uint32_t icon[16][16]) {
    for (int j = 0; j < 16; j++) {
        int py = y + j;
        if (py < 0 || py >= screen_h) continue;
        for (int i = 0; i < 16; i++) {
            int px = x + i;
            if (px < 0 || px >= screen_w) continue;
            uint32_t color = icon[j][i];
            if (color != ICON_TRANSPARENT) {
                back_buffer[py * screen_w + px] = color;
            }
        }
    }
}

void fb_draw_cursor(int x, int y) {
    for (int j = 0; j < 16; j++) {
        int py = y + j;
        if (py < 0 || py >= screen_h) continue;
        for (int i = 0; i < 16; i++) {
            int px = x + i;
            if (px < 0 || px >= screen_w) continue;
            uint32_t color = mouse_cursor[j][i];
            if (color != ICON_TRANSPARENT) {
                back_buffer[py * screen_w + px] = color;
            }
        }
    }
}

void fb_swap_buffers(void) {
    if (front_buffer == 0 || back_buffer == 0 || front_buffer == back_buffer) return;

    /* Copy back buffer to video memory scanline by scanline */
    for (int y = 0; y < screen_h; y++) {
        uint32_t* src = &back_buffer[y * screen_w];
        uint32_t* dst = &front_buffer[y * scanline_pitch];
        for (int x = 0; x < screen_w; x++) {
            uint32_t pixel = src[x];
            if (is_bgr) {
                /* Swap Red and Blue for BGR framebuffers */
                uint32_t r = (pixel >> 16) & 0xFF;
                uint32_t g = (pixel >> 8) & 0xFF;
                uint32_t b = pixel & 0xFF;
                pixel = (pixel & 0xFF000000) | (b << 16) | (g << 8) | r;
            }
            dst[x] = pixel;
        }
    }
}
