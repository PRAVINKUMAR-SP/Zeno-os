#ifndef ZENO_FRAMEBUFFER_H
#define ZENO_FRAMEBUFFER_H

#include <stdint.h>
#include <stddef.h>
#include "../../include/kernel/bootinfo.h"
#include "icons.h"
#include "font.h"

typedef struct {
    uint32_t bg_dark;
    uint32_t card_bg;
    uint32_t card_border;
    uint32_t accent;        /* Primary 1: Electric Cyan */
    uint32_t accent_glow;   /* Primary 2: Neon Purple */
    uint32_t text_primary;
    uint32_t text_secondary;
    uint32_t text_muted;
    uint32_t dock_bg;
    const char* name;
} Theme;

extern Theme current_theme;

void fb_init(BootInfo* boot_info);
void fb_set_theme(int theme_id);

void fb_set_brightness(int percent);
int fb_get_brightness(void);

void fb_set_volume(int percent);
int fb_get_volume(void);

void fb_clear(uint32_t color);
void fb_put_pixel(int x, int y, uint32_t color);
uint32_t fb_get_pixel(int x, int y);

void fb_draw_rect(int x, int y, int w, int h, uint32_t color);
void fb_draw_rect_outline(int x, int y, int w, int h, uint32_t color, int thickness);
void fb_draw_rounded_rect(int x, int y, int w, int h, int radius, uint32_t color);
void fb_draw_gradient_v(int x, int y, int w, int h, uint32_t top_color, uint32_t bottom_color);
void fb_draw_gradient_h(int x, int y, int w, int h, uint32_t left_color, uint32_t right_color);

void fb_draw_char(int x, int y, char c, uint32_t fg, uint32_t bg);
void fb_draw_string(int x, int y, const char* str, uint32_t fg);
void fb_draw_string_bg(int x, int y, const char* str, uint32_t fg, uint32_t bg);
void fb_draw_string_bold(int x, int y, const char* str, uint32_t fg);
void fb_draw_string_title(int x, int y, const char* str, uint32_t fg);
void fb_draw_pill_badge(int x, int y, const char* text, uint32_t bg_color, uint32_t text_color, uint32_t border_color);
void fb_draw_card(int x, int y, int w, int h, uint32_t bg_color, uint32_t border_color, uint32_t top_glow);
void fb_draw_signal_bars(int x, int y, int bars, uint32_t active_col, uint32_t inactive_col);
void fb_draw_traffic_lights(int x, int y);

void fb_draw_icon_24(int x, int y, const uint32_t icon[24][24]);
void fb_draw_icon_16(int x, int y, const uint32_t icon[16][16]);
void fb_draw_logo_banner(int x, int y);
void fb_draw_cursor(int x, int y);

void fb_swap_buffers(void);

int fb_get_width(void);
int fb_get_height(void);

#endif
