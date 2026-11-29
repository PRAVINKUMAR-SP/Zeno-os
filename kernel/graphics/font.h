#ifndef ZENO_FONT_H
#define ZENO_FONT_H

#include <stdint.h>

#define FONT_WIDTH 8
#define FONT_HEIGHT 16

/* Standard 8x16 VGA / BIOS bitmap font glyphs (ASCII 32 to 126) */
extern const uint8_t font_8x16[95][16];

#endif
