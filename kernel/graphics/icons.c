#include "icons.h"

#define T ICON_TRANSPARENT
#define W RGB(255, 255, 255)
#define K RGB(0, 0, 0)
#define S RGB(50, 50, 50)
#define B RGB(37, 99, 235)      /* Deep Cyber Blue */
#define C RGB(0, 229, 255)      /* Primary 1: Electric Cyan */
#define P RGB(192, 38, 211)     /* Primary 2: Neon Purple / Violet */
#define M RGB(232, 121, 249)    /* Magenta Highlight */
#define G RGB(34, 197, 94)      /* Emerald Green */
#define Y RGB(234, 179, 8)      /* Amber / Sun */
#define R RGB(239, 68, 68)      /* Crimson Red */
#define D RGB(15, 23, 42)       /* Obsidian Slate Dark */
#define L RGB(203, 213, 225)    /* Slate Light */

/* Mouse Cursor (16x16) */
const uint32_t mouse_cursor[16][16] = {
    {K,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {K,K,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {K,W,K,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {K,W,W,K,T,T,T,T,T,T,T,T,T,T,T,T},
    {K,W,W,W,K,T,T,T,T,T,T,T,T,T,T,T},
    {K,W,W,W,W,K,T,T,T,T,T,T,T,T,T,T},
    {K,W,W,W,W,W,K,T,T,T,T,T,T,T,T,T},
    {K,W,W,W,W,W,W,K,T,T,T,T,T,T,T,T},
    {K,W,W,W,W,W,W,W,K,T,T,T,T,T,T,T},
    {K,W,W,W,W,W,W,W,W,K,T,T,T,T,T,T},
    {K,W,W,W,W,W,K,K,K,K,T,T,T,T,T,T},
    {K,W,W,K,W,W,K,T,T,T,T,T,T,T,T,T},
    {K,W,K,T,K,W,W,K,T,T,T,T,T,T,T,T},
    {K,K,T,T,K,W,W,K,T,T,T,T,T,T,T,T},
    {K,T,T,T,T,K,W,W,K,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,K,K,T,T,T,T,T,T,T,T}
};

/* Zeno OS Planetary Logo (24x24) - Electric Cyan with Neon Purple Ring */
const uint32_t icon_zeno_logo_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,P,P,P,P,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,P,P,M,M,M,M,P,P,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,P,P,T,T,T,T,T,T,P,P,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,P,P,T,T,C,C,C,C,T,T,P,P,T,T,T,T,T,T},
    {T,T,T,T,T,P,P,T,C,C,W,W,C,C,C,C,T,P,P,T,T,T,T,T},
    {T,T,T,T,P,P,T,C,C,W,W,C,C,C,C,C,C,T,P,P,T,T,T,T},
    {T,T,T,P,P,T,C,C,C,C,C,C,C,C,C,C,C,C,T,P,P,T,T,T},
    {T,T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T},
    {T,P,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,P,T},
    {P,M,W,W,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,M,M,M,P},
    {T,P,P,P,P,P,B,B,B,B,B,B,B,B,B,B,B,B,P,P,P,P,P,T},
    {T,T,T,T,T,B,B,B,B,B,B,B,B,B,B,B,B,B,T,T,T,T,T,T},
    {T,T,T,T,T,B,B,B,B,B,B,B,B,B,B,B,B,B,T,T,T,T,T,T},
    {T,T,T,T,T,B,B,B,B,B,B,B,B,B,B,B,B,B,T,T,T,T,T,T},
    {T,T,T,T,T,T,B,B,B,B,B,B,B,B,B,B,B,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,B,B,B,B,B,B,B,B,B,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,P,P,M,M,M,M,P,P,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,P,P,P,P,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* This PC Icon (24x24) - Desktop Monitor with Glowing Cyan Screen & Purple Accent */
const uint32_t icon_this_pc_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,W,W,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,W,W,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,C,C,C,C,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,C,C,W,W,C,C,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,C,C,W,W,W,W,C,C,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,P,P,M,M,M,M,P,P,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,P,P,M,M,P,P,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,P,P,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,D,C,P,T,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T},
    {T,T,T,T,T,T,T,T,T,P,P,C,C,P,P,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,P,P,C,C,P,P,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,P,P,C,C,P,P,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T,T,T,T},
    {T,T,T,T,T,P,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T,T,T,T},
    {T,T,T,T,T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Recycle Bin Icon (24x24) - Wastebasket with Cyan & Purple Recycle Arrows */
const uint32_t icon_recycle_bin_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,P,P,P,P,P,P,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,P,C,C,C,C,C,C,P,T,T,T,T,T,T,T,T,T},
    {T,T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T},
    {T,T,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,T,T,T},
    {T,T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T},
    {T,T,T,P,P,D,D,D,D,D,D,D,D,D,D,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,D,D,T,C,C,T,T,D,D,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,D,T,C,C,C,C,T,T,D,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,T,C,C,T,T,C,C,T,T,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,T,T,T,T,T,T,C,C,T,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,T,P,P,T,T,T,C,C,T,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,P,P,P,P,T,T,C,C,T,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,T,P,P,T,T,T,T,T,T,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,T,P,P,T,T,P,P,T,T,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,D,T,P,P,P,P,T,T,D,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,D,D,T,P,P,T,T,D,D,D,D,P,P,T,T,T,T,T},
    {T,T,T,P,P,D,D,D,D,D,D,D,D,D,D,D,D,P,P,T,T,T,T,T},
    {T,T,T,T,P,P,D,D,D,D,D,D,D,D,D,D,P,P,T,T,T,T,T,T},
    {T,T,T,T,P,P,D,D,D,D,D,D,D,D,D,D,P,P,T,T,T,T,T,T},
    {T,T,T,T,T,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,C,C,C,C,C,C,C,C,C,C,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Notepad Icon (24x24) - Clean Notepad with Cyan & Purple Highlights */
const uint32_t icon_notepad_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,C,C,C,C,C,C,C,C,C,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,W,W,W,W,W,W,W,W,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,D,D,D,D,D,D,D,W,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,W,W,W,W,W,W,W,W,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,D,D,D,D,D,D,D,W,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,W,W,W,W,W,W,W,W,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,D,D,D,D,D,D,D,W,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,W,W,W,W,W,W,W,W,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,D,D,D,D,D,D,D,W,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,P,C,W,W,W,W,W,W,W,W,W,C,P,T,T,T,T,T,P,P,T},
    {T,T,T,P,C,W,D,D,D,D,W,W,W,W,C,P,T,T,T,P,P,C,P,T},
    {T,T,T,P,C,W,W,W,W,W,W,W,W,W,C,P,T,T,P,C,C,P,T,T},
    {T,T,T,P,C,W,D,D,D,W,W,W,W,W,C,P,T,P,C,C,P,T,T,T},
    {T,T,T,P,C,W,W,W,W,W,W,W,W,W,C,P,P,C,C,P,T,T,T,T},
    {T,T,T,P,C,W,D,D,W,W,W,W,W,W,C,P,C,C,P,T,T,T,T,T},
    {T,T,T,P,C,W,W,W,W,W,W,W,W,W,P,C,C,P,T,T,T,T,T,T},
    {T,T,T,P,C,C,C,C,C,C,C,C,C,P,C,C,P,T,T,T,T,T,T,T},
    {T,T,T,P,P,P,P,P,P,P,P,P,P,C,C,P,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,P,C,P,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,P,P,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Microsoft Edge Icon (24x24) - Iconic Blue/Cyan Wave Swirl */
const uint32_t icon_edge_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,C,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,C,C,C,C,C,C,C,C,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,C,C,C,W,W,W,W,C,C,C,C,T,T,T,T,T,T,T,T},
    {T,T,T,T,C,C,C,W,W,W,W,W,W,C,C,C,C,T,T,T,T,T,T,T},
    {T,T,T,C,C,C,W,W,C,C,C,W,W,W,C,C,C,C,T,T,T,T,T,T},
    {T,T,C,C,C,W,W,C,C,C,C,C,W,W,C,C,C,C,C,T,T,T,T,T},
    {T,T,C,C,W,W,C,C,T,T,T,C,C,W,W,C,C,C,C,T,T,T,T,T},
    {T,C,C,C,W,W,C,T,T,T,T,T,C,C,W,W,C,C,C,C,T,T,T,T},
    {T,C,C,C,W,W,C,T,T,T,T,T,T,C,W,W,C,C,C,C,T,T,T,T},
    {T,C,C,C,C,C,C,T,T,T,T,T,T,T,C,W,C,C,C,C,T,T,T,T},
    {T,C,C,B,B,B,B,B,B,B,B,T,T,T,C,C,C,C,C,C,T,T,T,T},
    {T,C,B,B,B,B,B,B,B,B,B,B,B,T,T,C,C,C,C,C,T,T,T,T},
    {T,C,B,B,B,D,D,D,D,B,B,B,B,B,T,T,C,C,C,C,T,T,T,T},
    {T,C,B,B,D,D,D,D,D,D,B,B,B,B,B,T,C,C,C,C,T,T,T,T},
    {T,C,B,B,D,D,D,D,D,D,D,B,B,B,B,C,C,C,C,C,T,T,T,T},
    {T,T,B,B,D,D,D,D,D,D,D,B,B,B,B,C,C,C,C,T,T,T,T,T},
    {T,T,B,B,B,D,D,D,D,D,B,B,B,B,C,C,C,C,C,T,T,T,T,T},
    {T,T,T,B,B,B,B,D,D,B,B,B,B,C,C,C,C,C,T,T,T,T,T,T},
    {T,T,T,T,B,B,B,B,B,B,B,B,C,C,C,C,C,T,T,T,T,T,T,T},
    {T,T,T,T,T,B,B,B,B,B,C,C,C,C,C,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,C,C,C,C,C,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Terminal Icon (24x24) */
const uint32_t icon_terminal_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,C,C,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,C,C,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,C,C,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,C,C,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,C,C,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,C,C,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,C,C,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,P,P,P,P,P,P,P,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,P,P,P,P,P,P,P,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Files Explorer Icon (24x24) */
const uint32_t icon_files_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,P,P,P,P,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,P,M,M,M,M,P,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,P,M,M,M,M,M,M,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T},
    {T,P,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,M,P,T,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,W,W,W,W,W,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,W,W,W,W,W,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Settings Gear Icon (24x24) */
const uint32_t icon_settings_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,C,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,C,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,C,C,T,T,P,P,P,P,P,P,P,P,T,T,C,C,T,T,T,T,T},
    {T,T,T,C,C,T,P,P,M,M,M,M,M,M,P,P,T,C,C,T,T,T,T,T},
    {T,T,T,T,T,P,P,M,M,M,M,M,M,M,M,P,P,T,T,T,T,T,T,T},
    {T,T,T,T,P,P,M,M,P,P,P,P,P,P,M,M,P,P,T,T,T,T,T,T},
    {T,T,T,P,P,M,M,P,P,T,T,T,T,P,P,M,M,P,P,T,T,T,T,T},
    {T,T,P,P,M,M,P,P,T,T,T,T,T,T,P,P,M,M,P,P,T,T,T,T},
    {T,C,C,M,M,M,P,T,T,T,T,T,T,T,T,P,M,M,M,C,C,T,T,T},
    {T,C,C,M,M,M,P,T,T,T,T,T,T,T,T,P,M,M,M,C,C,T,T,T},
    {T,C,C,M,M,M,P,T,T,T,T,T,T,T,T,P,M,M,M,C,C,T,T,T},
    {T,C,C,M,M,M,P,T,T,T,T,T,T,T,T,P,M,M,M,C,C,T,T,T},
    {T,T,P,P,M,M,P,P,T,T,T,T,T,T,P,P,M,M,P,P,T,T,T,T},
    {T,T,T,P,P,M,M,P,P,T,T,T,T,P,P,M,M,P,P,T,T,T,T,T},
    {T,T,T,T,P,P,M,M,P,P,P,P,P,P,M,M,P,P,T,T,T,T,T,T},
    {T,T,T,T,T,P,P,M,M,M,M,M,M,M,M,P,P,T,T,T,T,T,T,T},
    {T,T,T,C,C,T,P,P,M,M,M,M,M,M,P,P,T,C,C,T,T,T,T,T},
    {T,T,T,C,C,T,T,P,P,P,P,P,P,P,P,T,T,C,C,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,C,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,C,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* ZENO AI Assistant Sparkle Icon (24x24) */
const uint32_t icon_ai_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,C,W,W,C,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,C,W,W,C,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,C,W,W,C,C,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,C,C,W,W,W,W,C,C,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,C,C,C,W,W,W,W,W,W,C,C,C,T,T,T,T,T,T},
    {T,T,C,C,C,C,C,W,W,W,W,W,W,W,W,W,W,C,C,C,C,C,T,T},
    {T,T,C,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,C,T,T},
    {T,T,T,C,C,C,C,C,W,W,W,W,W,W,W,W,C,C,C,C,C,T,T,T},
    {T,T,T,T,T,T,C,C,C,W,W,W,W,W,W,C,C,C,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,C,C,W,W,W,W,C,C,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,C,W,W,C,C,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,C,W,W,C,T,T,T,P,P,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,C,W,W,C,T,T,P,M,M,P,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,C,C,T,T,P,M,W,W,M,P,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,P,M,M,P,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,P,P,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* System Monitor Activity Icon (24x24) */
const uint32_t icon_sysmon_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,C,T,T,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,C,C,T,T,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,T,C,C,T,T,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,T,T,C,C,T,T,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,C,C,C,C,T,T,C,C,T,T,P,P,T,T,C,C,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,C,C,T,P,P,P,P,T,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,C,C,P,P,T,T,P,P,T,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,C,C,P,T,T,T,T,P,P,D,C,P,T,T},
    {T,P,C,D,T,T,T,T,T,T,C,P,P,T,T,T,T,T,P,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,C,P,T,T,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,P,P,T,T,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,P,T,T,T,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,P,T,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,P,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* WiFi Icon (16x16) */
const uint32_t icon_wifi_16[16][16] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,C,C,C,C,C,C,C,C,C,C,T,T,T},
    {T,T,C,C,C,W,W,W,W,W,C,C,C,C,T,T},
    {T,C,C,T,T,T,T,T,T,T,T,T,T,C,C,T},
    {T,T,T,T,T,P,P,P,P,P,P,T,T,T,T,T},
    {T,T,T,T,P,P,M,M,M,M,P,P,T,T,T,T},
    {T,T,T,P,P,T,T,T,T,T,T,P,P,T,T,T},
    {T,T,T,T,T,T,T,C,C,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,C,C,C,C,T,T,T,T,T,T},
    {T,T,T,T,T,C,C,T,T,C,C,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,W,W,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,W,W,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Audio Speaker Icon (16x16) */
const uint32_t icon_audio_16[16][16] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,C,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,C,C,T,T,T,P,T,T,T,T},
    {T,T,T,T,T,C,C,C,T,T,P,P,T,T,T,T},
    {T,T,C,C,C,C,C,C,T,T,P,P,P,T,T,T},
    {T,T,C,C,C,C,C,C,T,T,T,P,P,T,T,T},
    {T,T,C,C,C,C,C,C,T,T,T,P,P,T,T,T},
    {T,T,C,C,C,C,C,C,T,T,T,P,P,T,T,T},
    {T,T,C,C,C,C,C,C,T,T,P,P,P,T,T,T},
    {T,T,T,T,T,C,C,C,T,T,P,P,T,T,T,T},
    {T,T,T,T,T,T,C,C,T,T,T,P,T,T,T,T},
    {T,T,T,T,T,T,T,C,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Battery Icon (16x16) */
const uint32_t icon_battery_16[16][16] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,C,C,C,C,C,C,C,C,C,C,C,C,T,T,T},
    {T,C,G,G,G,G,G,G,G,G,T,T,C,T,T,T},
    {T,C,G,G,G,G,G,G,G,G,T,T,C,P,P,T},
    {T,C,G,G,G,G,G,G,G,G,T,T,C,P,P,T},
    {T,C,G,G,G,G,G,G,G,G,T,T,C,P,P,T},
    {T,C,G,G,G,G,G,G,G,G,T,T,C,P,P,T},
    {T,C,G,G,G,G,G,G,G,G,T,T,C,T,T,T},
    {T,C,C,C,C,C,C,C,C,C,C,C,C,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Brightness Sun Icon (16x16) */
const uint32_t icon_brightness_16[16][16] = {
    {T,T,T,T,T,T,T,C,C,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,C,C,T,T,T,T,T,T,T},
    {T,T,P,T,T,T,T,T,T,T,T,T,T,P,T,T},
    {T,T,T,P,T,T,T,T,T,T,T,T,P,T,T,T},
    {T,T,T,T,T,C,C,C,C,C,C,T,T,T,T,T},
    {T,T,T,T,C,C,W,W,W,W,C,C,T,T,T,T},
    {T,T,T,T,C,W,W,W,W,W,W,C,T,T,T,T},
    {C,C,T,T,C,W,W,W,W,W,W,C,T,T,C,C},
    {C,C,T,T,C,W,W,W,W,W,W,C,T,T,C,C},
    {T,T,T,T,C,W,W,W,W,W,W,C,T,T,T,T},
    {T,T,T,T,C,C,W,W,W,W,C,C,T,T,T,T},
    {T,T,T,T,T,C,C,C,C,C,C,T,T,T,T,T},
    {T,T,T,P,T,T,T,T,T,T,T,T,P,T,T,T},
    {T,T,P,T,T,T,T,T,T,T,T,T,T,P,T,T},
    {T,T,T,T,T,T,T,C,C,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,C,C,T,T,T,T,T,T,T}
};

/* Storage Disk Icon (16x16) */
const uint32_t icon_disk_16[16][16] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,P,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,C,P,T},
    {T,P,C,D,W,W,W,W,W,W,W,W,D,C,P,T},
    {T,P,C,D,W,W,W,W,W,W,W,W,D,C,P,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,C,P,T},
    {T,P,C,D,G,T,T,C,C,C,C,T,D,C,P,T},
    {T,P,C,D,G,T,T,C,C,C,C,T,D,C,P,T},
    {T,P,C,D,D,D,D,D,D,D,D,D,D,C,P,T},
    {T,P,C,C,C,C,C,C,C,C,C,C,C,C,P,T},
    {T,P,P,P,P,P,P,P,P,P,P,P,P,P,P,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Edge Browser Icon (16x16) */
const uint32_t icon_edge_16[16][16] = {
    {T,T,T,T,T,C,C,C,T,T,T,T,T,T,T,T},
    {T,T,T,C,C,W,W,C,C,T,T,T,T,T,T,T},
    {T,T,C,C,W,W,W,W,C,C,T,T,T,T,T,T},
    {T,C,C,W,W,C,C,W,W,C,C,T,T,T,T,T},
    {T,C,W,W,C,T,T,C,W,W,C,C,T,T,T,T},
    {C,C,W,W,C,T,T,T,C,W,C,C,C,T,T,T},
    {C,C,C,C,C,T,T,T,T,C,C,C,C,T,T,T},
    {C,C,B,B,B,B,B,T,T,C,C,C,C,T,T,T},
    {C,B,B,B,D,D,B,B,T,T,C,C,C,T,T,T},
    {C,B,D,D,D,D,B,B,B,T,C,C,C,T,T,T},
    {T,B,D,D,D,D,B,B,B,C,C,C,T,T,T,T},
    {T,B,B,D,D,B,B,B,C,C,C,C,T,T,T,T},
    {T,T,B,B,B,B,B,C,C,C,C,T,T,T,T,T},
    {T,T,T,B,B,C,C,C,C,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Files Folder Icon (16x16) */
const uint32_t icon_files_16[16][16] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,C,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,C,C,C,C,C,T,T,T,T,T,T,T,T,T,T},
    {T,C,C,C,C,C,C,C,C,C,C,C,C,C,T,T},
    {T,C,P,P,P,P,P,P,P,P,P,P,P,C,T,T},
    {T,C,P,P,P,P,P,P,P,P,P,P,P,C,T,T},
    {T,C,P,P,P,P,P,P,P,P,P,P,P,C,T,T},
    {T,C,P,P,P,P,P,P,P,P,P,P,P,C,T,T},
    {T,C,P,P,P,P,P,P,P,P,P,P,P,C,T,T},
    {T,C,P,P,P,P,P,P,P,P,P,P,P,C,T,T},
    {T,C,P,P,P,P,P,P,P,P,P,P,P,C,T,T},
    {T,C,P,P,P,P,P,P,P,P,P,P,P,C,T,T},
    {T,C,C,C,C,C,C,C,C,C,C,C,C,C,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};
