#include "framebuffer.h"
#include "zeno_banner.h"
#include "../memory/heap.h"
#include "../memory/pmm.h"

static uint32_t* front_buffer = 0;
static uint32_t* back_buffer = 0;
static int screen_w = 1280;
static int screen_h = 800;
static int scanline_pitch = 1280;
static int is_bgr = 0;

static int os_brightness = 90; /* 10 to 100 percent */
static int os_volume = 75;     /* 0 to 100 percent */

Theme current_theme;

/* Primary Two Colors of Zeno~OS:
   Primary 1: Electric Cyan (0x00E5FF)
   Primary 2: Neon Purple / Ultraviolet (0xC026D3) */
static const Theme themes[3] = {
    {
        .name = "Zeno Cyber Dual-Tone",
        .bg_dark = RGB(9, 10, 20),           /* Deep Obsidian Space */
        .card_bg = RGB(17, 19, 34),          /* Frosted Glass Dark */
        .card_border = RGB(36, 42, 68),      /* Subtle Glass Border */
        .accent = RGB(0, 229, 255),          /* Primary 1: Electric Cyan */
        .accent_glow = RGB(192, 38, 211),    /* Primary 2: Neon Purple */
        .text_primary = RGB(248, 250, 255),  /* Pure Ice White */
        .text_secondary = RGB(165, 243, 252),/* Cyan Tint */
        .text_muted = RGB(148, 163, 184),    /* Slate Lavender */
        .dock_bg = RGB(12, 14, 26)           /* Taskbar Glass */
    },
    {
        .name = "Neon Ultraviolet",
        .bg_dark = RGB(12, 7, 24),
        .card_bg = RGB(24, 14, 44),
        .card_border = RGB(58, 32, 92),
        .accent = RGB(192, 38, 211),
        .accent_glow = RGB(0, 229, 255),
        .text_primary = RGB(255, 255, 255),
        .text_secondary = RGB(232, 121, 249),
        .text_muted = RGB(168, 136, 198),
        .dock_bg = RGB(20, 10, 36)
    },
    {
        .name = "Electric Cyan Matrix",
        .bg_dark = RGB(5, 16, 24),
        .card_bg = RGB(10, 32, 48),
        .card_border = RGB(18, 64, 96),
        .accent = RGB(0, 229, 255),
        .accent_glow = RGB(56, 189, 248),
        .text_primary = RGB(240, 253, 255),
        .text_secondary = RGB(165, 243, 252),
        .text_muted = RGB(82, 132, 160),
        .dock_bg = RGB(8, 26, 40)
    }
};

void fb_set_theme(int theme_id) {
    if (theme_id >= 0 && theme_id < 3) {
        current_theme = themes[theme_id];
    }
}

void fb_set_brightness(int percent) {
    if (percent < 15) percent = 15;
    if (percent > 100) percent = 100;
    os_brightness = percent;
}

int fb_get_brightness(void) {
    return os_brightness;
}

void fb_set_volume(int percent) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    os_volume = percent;
}

int fb_get_volume(void) {
    return os_volume;
}

void fb_init(BootInfo* boot_info) {
    front_buffer = (uint32_t*)boot_info->framebuffer_base;
    screen_w = (int)boot_info->screen_width;
    screen_h = (int)boot_info->screen_height;
    scanline_pitch = (int)boot_info->pixels_per_scanline;

    /* Check pixel format */
    is_bgr = (boot_info->pixel_format == 0);

    current_theme = themes[0]; /* Default Zeno Cyber Dual-Tone */

    /* Allocate back buffer using PMM physical pages */
    size_t buffer_size = (size_t)screen_w * (size_t)screen_h * sizeof(uint32_t);
    size_t pages_needed = (buffer_size + 4095) / 4096;
    back_buffer = (uint32_t*)pmm_alloc_pages(pages_needed);
    if (back_buffer == 0) {
        back_buffer = front_buffer;
    } else {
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
    if (w <= 0 || h <= 0) return;
    int x1 = x < 0 ? 0 : x;
    int y1 = y < 0 ? 0 : y;
    int x2 = (x + w) > screen_w ? screen_w : (x + w);
    int y2 = (y + h) > screen_h ? screen_h : (y + h);

    for (int cy = y1; cy < y2; cy++) {
        uint32_t* row = &back_buffer[cy * screen_w + x1];
        int count = x2 - x1;
        for (int cx = 0; cx < count; cx++) {
            row[cx] = color;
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
    fb_draw_rect(x, y, w, h, color);
}

void fb_draw_gradient_v(int x, int y, int w, int h, uint32_t top_color, uint32_t bottom_color) {
    if (h <= 0 || w <= 0) return;
    int r1 = (top_color >> 16) & 0xFF;
    int g1 = (top_color >> 8) & 0xFF;
    int b1 = top_color & 0xFF;
    int r2 = (bottom_color >> 16) & 0xFF;
    int g2 = (bottom_color >> 8) & 0xFF;
    int b2 = bottom_color & 0xFF;

    for (int cy = 0; cy < h; cy++) {
        int py = y + cy;
        if (py < 0 || py >= screen_h) continue;
        int r = r1 + ((r2 - r1) * cy) / h;
        int g = g1 + ((g2 - g1) * cy) / h;
        int b = b1 + ((b2 - b1) * cy) / h;
        uint32_t line_color = RGB(r, g, b);

        int px1 = x < 0 ? 0 : x;
        int px2 = (x + w) > screen_w ? screen_w : (x + w);
        for (int px = px1; px < px2; px++) {
            back_buffer[py * screen_w + px] = line_color;
        }
    }
}

void fb_draw_gradient_h(int x, int y, int w, int h, uint32_t left_color, uint32_t right_color) {
    if (h <= 0 || w <= 0) return;
    int r1 = (left_color >> 16) & 0xFF;
    int g1 = (left_color >> 8) & 0xFF;
    int b1 = left_color & 0xFF;
    int r2 = (right_color >> 16) & 0xFF;
    int g2 = (right_color >> 8) & 0xFF;
    int b2 = right_color & 0xFF;

    for (int cx = 0; cx < w; cx++) {
        int px = x + cx;
        if (px < 0 || px >= screen_w) continue;
        int r = r1 + ((r2 - r1) * cx) / w;
        int g = g1 + ((g2 - g1) * cx) / w;
        int b = b1 + ((b2 - b1) * cx) / w;
        uint32_t col = RGB(r, g, b);

        int py1 = y < 0 ? 0 : y;
        int py2 = (y + h) > screen_h ? screen_h : (y + h);
        for (int py = py1; py < py2; py++) {
            back_buffer[py * screen_w + px] = col;
        }
    }
}

void fb_draw_char(int x, int y, char c, uint32_t fg, uint32_t bg) {
    if (c < 32 || c > 126) c = ' ';
    const uint8_t* glyph = font_8x16[c - 32];

    for (int row = 0; row < 16; row++) {
        int py = y + row;
        if (py < 0 || py >= screen_h) continue;
        uint8_t line = glyph[row];

        for (int col = 0; col < 8; col++) {
            int px = x + col;
            if (px < 0 || px >= screen_w) continue;
            if (line & (1 << (7 - col))) {
                back_buffer[py * screen_w + px] = fg;
            } else if (bg != ICON_TRANSPARENT) {
                back_buffer[py * screen_w + px] = bg;
            }
        }
    }
}

void fb_draw_string(int x, int y, const char* str, uint32_t fg) {
    fb_draw_string_bg(x, y, str, fg, ICON_TRANSPARENT);
}

void fb_draw_string_bg(int x, int y, const char* str, uint32_t fg, uint32_t bg) {
    if (str == 0) return;
    int cx = x;
    int cy = y;

    while (*str) {
        if (*str == '\n') {
            cy += 18;
            cx = x;
        } else if (*str == '\r') {
            /* ignore carriage return */
        } else if (*str == '\t') {
            cx += 8 * 4;
        } else {
            fb_draw_char(cx, cy, *str, fg, bg);
            cx += 8;
        }
        str++;
    }
}

void fb_draw_string_bold(int x, int y, const char* str, uint32_t fg) {
    if (str == 0) return;
    int cx = x;
    int cy = y;

    while (*str) {
        if (*str == '\n') {
            cy += 18;
            cx = x;
        } else if (*str == '\r') {
            /* ignore */
        } else if (*str == '\t') {
            cx += 9 * 4;
        } else {
            char c = *str;
            if (c < 32 || c > 126) c = ' ';
            const uint8_t* glyph = font_8x16[c - 32];
            for (int row = 0; row < 16; row++) {
                int py = cy + row;
                if (py < 0 || py >= screen_h) continue;
                uint8_t line = glyph[row];
                for (int col = 0; col < 8; col++) {
                    if (line & (1 << (7 - col))) {
                        int px1 = cx + col;
                        int px2 = px1 + 1;
                        if (px1 >= 0 && px1 < screen_w) back_buffer[py * screen_w + px1] = fg;
                        if (px2 >= 0 && px2 < screen_w) back_buffer[py * screen_w + px2] = fg;
                    }
                }
            }
            cx += 9;
        }
        str++;
    }
}

void fb_draw_string_title(int x, int y, const char* str, uint32_t fg) {
    if (str == 0) return;
    int cx = x;
    int cy = y;

    while (*str) {
        if (*str == '\n') {
            cy += 28;
            cx = x;
        } else if (*str == '\r') {
            /* ignore */
        } else if (*str == '\t') {
            cx += 14 * 4;
        } else {
            char c = *str;
            if (c < 32 || c > 126) c = ' ';
            const uint8_t* glyph = font_8x16[c - 32];
            /* 1.5x - 2x scaled crisp bold headline glyph */
            for (int row = 0; row < 16; row++) {
                int py0 = cy + (row * 14) / 10;
                int py1 = py0 + 1;
                uint8_t line = glyph[row];
                for (int col = 0; col < 8; col++) {
                    if (line & (1 << (7 - col))) {
                        int px0 = cx + (col * 14) / 10;
                        int px1 = px0 + 1;
                        if (py0 >= 0 && py0 < screen_h) {
                            if (px0 >= 0 && px0 < screen_w) back_buffer[py0 * screen_w + px0] = fg;
                            if (px1 >= 0 && px1 < screen_w) back_buffer[py0 * screen_w + px1] = fg;
                        }
                        if (py1 >= 0 && py1 < screen_h) {
                            if (px0 >= 0 && px0 < screen_w) back_buffer[py1 * screen_w + px0] = fg;
                            if (px1 >= 0 && px1 < screen_w) back_buffer[py1 * screen_w + px1] = fg;
                        }
                    }
                }
            }
            cx += 12;
        }
        str++;
    }
}

void fb_draw_pill_badge(int x, int y, const char* text, uint32_t bg_color, uint32_t text_color, uint32_t border_color) {
    if (text == 0) return;
    int len = 0;
    while (text[len]) len++;
    int badge_w = (len * 8) + 16;
    int badge_h = 20;

    fb_draw_rounded_rect(x, y, badge_w, badge_h, 4, bg_color);
    if (border_color != 0) {
        fb_draw_rect_outline(x, y, badge_w, badge_h, border_color, 1);
    }
    fb_draw_string(x + 8, y + 2, text, text_color);
}

void fb_draw_card(int x, int y, int w, int h, uint32_t bg_color, uint32_t border_color, uint32_t top_glow) {
    fb_draw_rounded_rect(x, y, w, h, 6, bg_color);
    fb_draw_rect_outline(x, y, w, h, border_color, 1);
    if (top_glow != 0) {
        fb_draw_gradient_h(x + 2, y, w - 4, 3, top_glow, current_theme.accent_glow);
    }
}

void fb_draw_signal_bars(int x, int y, int bars, uint32_t active_col, uint32_t inactive_col) {
    int heights[4] = { 4, 7, 10, 13 };
    for (int b = 0; b < 4; b++) {
        int bx = x + (b * 5);
        int by = y + 13 - heights[b];
        uint32_t col = (b < bars) ? active_col : inactive_col;
        fb_draw_rect(bx, by, 3, heights[b], col);
    }
}

void fb_draw_traffic_lights(int x, int y) {
    /* macOS style window control traffic lights */
    /* Close (Red) */
    fb_draw_rounded_rect(x, y, 12, 12, 6, RGB(255, 95, 86));
    /* Minimize (Yellow) */
    fb_draw_rounded_rect(x + 18, y, 12, 12, 6, RGB(255, 189, 46));
    /* Maximize (Green) */
    fb_draw_rounded_rect(x + 36, y, 12, 12, 6, RGB(39, 201, 63));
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

void fb_draw_logo_banner(int x, int y) {
    for (int j = 0; j < LOGO_BANNER_H; j++) {
        int py = y + j;
        if (py < 0 || py >= screen_h) continue;
        for (int i = 0; i < LOGO_BANNER_W; i++) {
            int px = x + i;
            if (px < 0 || px >= screen_w) continue;
            uint32_t p = zeno_logo_banner[j * LOGO_BANNER_W + i];
            uint32_t a = (p >> 24) & 0xFF;
            if (a == 0) continue;
            if (a >= 250) {
                back_buffer[py * screen_w + px] = p & 0x00FFFFFF;
            } else {
                uint32_t bg = back_buffer[py * screen_w + px];
                uint32_t rb = (bg >> 16) & 0xFF;
                uint32_t gb = (bg >> 8) & 0xFF;
                uint32_t bb = bg & 0xFF;
                uint32_t rf = (p >> 16) & 0xFF;
                uint32_t gf = (p >> 8) & 0xFF;
                uint32_t bf = p & 0xFF;
                uint32_t r = (rf * a + rb * (255 - a)) / 255;
                uint32_t g = (gf * a + gb * (255 - a)) / 255;
                uint32_t b = (bf * a + bb * (255 - a)) / 255;
                back_buffer[py * screen_w + px] = (r << 16) | (g << 8) | b;
            }
        }
    }
}

void fb_swap_buffers(void) {
    if (front_buffer == 0 || back_buffer == 0 || front_buffer == back_buffer) return;

    if (os_brightness >= 100 && !is_bgr) {
        /* High-speed fast linear copy when at full brightness and standard RGB */
        for (int y = 0; y < screen_h; y++) {
            uint32_t* src = &back_buffer[y * screen_w];
            uint32_t* dst = &front_buffer[y * scanline_pitch];
            for (int x = 0; x < screen_w; x++) {
                dst[x] = src[x];
            }
        }
        return;
    }

    /* Copy back buffer to video memory with software brightness scaling & BGR support */
    for (int y = 0; y < screen_h; y++) {
        uint32_t* src = &back_buffer[y * screen_w];
        uint32_t* dst = &front_buffer[y * scanline_pitch];
        for (int x = 0; x < screen_w; x++) {
            uint32_t pixel = src[x];
            uint32_t r = (pixel >> 16) & 0xFF;
            uint32_t g = (pixel >> 8) & 0xFF;
            uint32_t b = pixel & 0xFF;

            /* Apply system brightness */
            if (os_brightness < 100) {
                r = (r * (uint32_t)os_brightness) / 100;
                g = (g * (uint32_t)os_brightness) / 100;
                b = (b * (uint32_t)os_brightness) / 100;
            }

            if (is_bgr) {
                /* Swap Red and Blue for BGR framebuffers */
                pixel = (pixel & 0xFF000000) | (b << 16) | (g << 8) | r;
            } else {
                pixel = (pixel & 0xFF000000) | (r << 16) | (g << 8) | b;
            }
            dst[x] = pixel;
        }
    }
}
