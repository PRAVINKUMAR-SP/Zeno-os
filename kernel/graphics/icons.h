#ifndef ZENO_ICONS_H
#define ZENO_ICONS_H

#include <stdint.h>

#define ICON_TRANSPARENT 0x00000000

/* Color palette helper macro (ARGB) */
#define RGB(r, g, b)    (0xFF000000 | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))
#define RGBA(r, g, b, a) (((uint32_t)(a) << 24) | ((uint32_t)(r) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(b))

/* Primary Two Colors of Zeno~OS */
#define ZENO_CYAN   RGB(0, 229, 255)   /* Electric Cyber Cyan (#00E5FF) */
#define ZENO_PURPLE RGB(192, 38, 211)  /* Neon Magenta / Violet (#C026D3) */

/* Mouse Pointer (16x16) */
extern const uint32_t mouse_cursor[16][16];

/* App & System Icons (24x24) */
extern const uint32_t icon_zeno_logo_24[24][24];
extern const uint32_t icon_this_pc_24[24][24];
extern const uint32_t icon_recycle_bin_24[24][24];
extern const uint32_t icon_notepad_24[24][24];
extern const uint32_t icon_edge_24[24][24];
extern const uint32_t icon_terminal_24[24][24];
extern const uint32_t icon_files_24[24][24];
extern const uint32_t icon_settings_24[24][24];
extern const uint32_t icon_ai_24[24][24];
extern const uint32_t icon_sysmon_24[24][24];

/* Status Bar & List Icons (16x16) */
extern const uint32_t icon_wifi_16[16][16];
extern const uint32_t icon_audio_16[16][16];
extern const uint32_t icon_battery_16[16][16];
extern const uint32_t icon_files_16[16][16];
extern const uint32_t icon_brightness_16[16][16];
extern const uint32_t icon_disk_16[16][16];
extern const uint32_t icon_edge_16[16][16];

#endif
