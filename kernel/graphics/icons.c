#include "icons.h"

#define T ICON_TRANSPARENT
#define W RGB(255, 255, 255)
#define K RGB(0, 0, 0)
#define S RGB(50, 50, 50)
#define B RGB(37, 99, 235)      /* Zeno Blue */
#define C RGB(56, 189, 248)     /* Neon Cyan */
#define G RGB(34, 197, 94)      /* Emerald Green */
#define Y RGB(234, 179, 8)      /* Amber / Gold */
#define P RGB(168, 85, 247)     /* Royal Purple */
#define R RGB(239, 68, 68)      /* Crimson Red */
#define D RGB(30, 41, 59)       /* Slate Dark */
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

/* Zeno OS Logo (24x24) */
const uint32_t icon_zeno_logo_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,T,T},
    {T,B,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,B,T},
    {T,B,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,C,B,T},
    {T,B,C,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,C,B,T},
    {T,B,C,D,D,D,D,D,D,D,D,D,D,D,C,C,C,W,W,D,D,C,B,T},
    {T,B,C,D,D,D,D,D,D,D,D,D,D,C,C,C,D,D,D,D,D,C,B,T},
    {T,B,C,D,D,D,D,D,D,D,D,D,C,C,C,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,D,D,D,D,D,D,D,C,C,C,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,D,D,D,D,D,D,C,C,C,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,D,D,D,D,D,C,C,C,D,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,D,D,D,D,C,C,C,D,D,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,D,D,D,C,C,C,D,D,D,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,D,D,C,C,C,D,D,D,D,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,D,C,C,C,D,D,D,D,D,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,W,W,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,C,B,T},
    {T,B,C,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,D,D,C,B,T},
    {T,B,C,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,C,B,T},
    {T,B,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,C,B,T},
    {T,T,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,B,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Terminal Icon (24x24) */
const uint32_t icon_terminal_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,T,T},
    {T,D,L,L,L,L,L,L,L,L,L,L,L,L,L,L,L,L,L,L,L,L,D,T},
    {T,D,L,R,T,Y,T,G,T,L,L,L,L,L,L,L,L,L,L,L,L,L,D,T},
    {T,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,T},
    {T,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,T},
    {T,D,K,K,G,T,T,T,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,G,G,T,T,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,G,G,G,T,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,G,G,G,G,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,G,G,G,T,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,G,G,T,T,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,G,T,T,T,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,T,T,T,T,T,T,G,G,G,G,G,G,G,T,T,K,K,K,D,T},
    {T,D,K,K,T,T,T,T,T,T,G,G,G,G,G,G,G,T,T,K,K,K,D,T},
    {T,D,K,K,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,K,K,K,D,T},
    {T,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,T},
    {T,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,T},
    {T,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,T},
    {T,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,T},
    {T,T,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* File Explorer Icon (24x24) */
const uint32_t icon_files_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,Y,Y,Y,Y,Y,Y,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,Y,Y,D,D,D,D,D,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T,T},
    {T,Y,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,Y,T,T,T},
    {T,Y,D,W,W,B,B,B,B,B,W,W,W,W,W,W,W,W,W,W,Y,T,T,T},
    {T,Y,D,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,W,Y,T,T,T},
    {T,Y,D,W,W,B,B,B,B,B,B,B,B,W,W,W,W,W,W,W,Y,T,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T},
    {T,T,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,Y,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* Settings Icon (24x24) */
const uint32_t icon_settings_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,L,L,L,L,L,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,L,L,L,L,L,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,L,L,T,T,T,D,D,D,D,D,D,D,T,T,T,L,L,T,T,T,T},
    {T,T,L,L,L,L,T,D,D,L,L,L,L,L,D,D,T,L,L,L,L,T,T,T},
    {T,T,T,L,L,T,D,D,L,L,L,L,L,L,L,D,D,T,L,L,T,T,T,T},
    {T,T,T,T,T,D,D,L,L,D,D,D,D,D,L,L,D,D,T,T,T,T,T,T},
    {T,T,T,T,D,D,L,L,D,D,C,C,C,D,D,L,L,D,D,T,T,T,T,T},
    {T,T,T,D,D,L,L,D,D,C,C,C,C,C,D,D,L,L,D,D,T,T,T,T},
    {T,L,L,D,L,L,D,D,C,C,C,C,C,C,C,D,D,L,L,D,L,L,T,T},
    {T,L,L,L,L,L,D,C,C,C,C,W,C,C,C,C,D,L,L,L,L,L,T,T},
    {T,L,L,L,L,L,D,C,C,C,W,W,W,C,C,C,D,L,L,L,L,L,T,T},
    {T,L,L,L,L,L,D,C,C,C,C,W,C,C,C,C,D,L,L,L,L,L,T,T},
    {T,L,L,D,L,L,D,D,C,C,C,C,C,C,C,D,D,L,L,D,L,L,T,T},
    {T,T,T,D,D,L,L,D,D,C,C,C,C,C,D,D,L,L,D,D,T,T,T,T},
    {T,T,T,T,D,D,L,L,D,D,C,C,C,D,D,L,L,D,D,T,T,T,T,T},
    {T,T,T,T,T,D,D,L,L,D,D,D,D,D,L,L,D,D,T,T,T,T,T,T},
    {T,T,T,L,L,T,D,D,L,L,L,L,L,L,L,D,D,T,L,L,T,T,T,T},
    {T,T,L,L,L,L,T,D,D,L,L,L,L,L,D,D,T,L,L,L,L,T,T,T},
    {T,T,T,L,L,T,T,T,D,D,D,D,D,D,D,T,T,T,L,L,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,L,L,L,L,L,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,L,L,L,L,L,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* ZENO AI Assistant Icon (24x24) */
const uint32_t icon_ai_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,C,W,W,C,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,W,W,W,W,C,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,C,W,W,P,P,W,W,C,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,C,W,P,P,P,P,P,P,W,C,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,C,W,P,P,C,C,C,C,P,P,W,C,T,T,T,T,T,T},
    {T,T,T,T,T,C,W,P,C,C,W,W,W,W,C,C,P,W,C,T,T,T,T,T},
    {T,T,T,T,C,W,P,C,W,W,W,W,W,W,W,W,C,P,W,C,T,T,T,T},
    {T,T,T,C,W,P,C,W,W,W,W,W,W,W,W,W,W,C,P,W,C,T,T,T},
    {T,T,C,W,P,P,C,W,W,W,W,W,W,W,W,W,W,C,P,P,W,C,T,T},
    {T,C,W,P,P,P,C,W,W,W,W,W,W,W,W,W,W,C,P,P,P,W,C,T},
    {T,C,W,P,P,P,C,W,W,W,W,W,W,W,W,W,W,C,P,P,P,W,C,T},
    {T,T,C,W,P,P,C,W,W,W,W,W,W,W,W,W,W,C,P,P,W,C,T,T},
    {T,T,T,C,W,P,C,W,W,W,W,W,W,W,W,W,W,C,P,W,C,T,T,T},
    {T,T,T,T,C,W,P,C,W,W,W,W,W,W,W,W,C,P,W,C,T,T,T,T},
    {T,T,T,T,T,C,W,P,C,C,W,W,W,W,C,C,P,W,C,T,T,T,T,T},
    {T,T,T,T,T,T,C,W,P,P,C,C,C,C,P,P,W,C,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,C,W,P,P,P,P,P,P,W,C,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,C,W,W,P,P,W,W,C,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,C,W,W,W,W,C,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,C,W,W,C,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,C,C,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* System Monitor Icon (24x24) */
const uint32_t icon_sysmon_24[24][24] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,T,T},
    {T,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,T},
    {T,D,K,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,K,K,G,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,K,G,G,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,G,K,G,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,G,K,G,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,G,K,K,G,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,G,G,G,G,G,K,K,K,G,K,K,G,G,G,G,G,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,K,K,G,K,G,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,K,K,G,G,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,K,D,T},
    {T,D,K,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,K,D,T},
    {T,D,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,K,D,T},
    {T,T,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,D,T,T},
    {T,T,T,T,T,T,T,T,T,D,D,D,D,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,D,D,D,D,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,D,D,D,D,D,D,D,D,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};

/* WiFi Icon (16x16) */
const uint32_t icon_wifi_16[16][16] = {
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,W,W,W,W,W,W,W,W,W,W,T,T,T},
    {T,T,W,W,W,W,W,W,W,W,W,W,W,W,T,T},
    {T,W,W,T,T,T,T,T,T,T,T,T,T,W,W,T},
    {T,T,T,T,T,W,W,W,W,W,W,T,T,T,T,T},
    {T,T,T,T,W,W,W,W,W,W,W,W,T,T,T,T},
    {T,T,T,W,W,T,T,T,T,T,T,W,W,T,T,T},
    {T,T,T,T,T,T,T,W,W,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,W,W,W,W,T,T,T,T,T,T},
    {T,T,T,T,T,W,W,T,T,W,W,T,T,T,T,T},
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
    {T,T,T,T,T,T,T,W,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,W,W,T,T,T,W,T,T,T,T},
    {T,T,T,T,T,W,W,W,T,T,W,W,T,T,T,T},
    {T,T,W,W,W,W,W,W,T,T,W,W,W,T,T,T},
    {T,T,W,W,W,W,W,W,T,T,T,W,W,T,T,T},
    {T,T,W,W,W,W,W,W,T,T,T,W,W,T,T,T},
    {T,T,W,W,W,W,W,W,T,T,T,W,W,T,T,T},
    {T,T,W,W,W,W,W,W,T,T,W,W,W,T,T,T},
    {T,T,T,T,T,W,W,W,T,T,W,W,T,T,T,T},
    {T,T,T,T,T,T,W,W,T,T,T,W,T,T,T,T},
    {T,T,T,T,T,T,T,W,T,T,T,T,T,T,T,T},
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
    {T,W,W,W,W,W,W,W,W,W,W,W,W,T,T,T},
    {T,W,G,G,G,G,G,G,G,G,T,T,W,T,T,T},
    {T,W,G,G,G,G,G,G,G,G,T,T,W,W,W,T},
    {T,W,G,G,G,G,G,G,G,G,T,T,W,W,W,T},
    {T,W,G,G,G,G,G,G,G,G,T,T,W,W,W,T},
    {T,W,G,G,G,G,G,G,G,G,T,T,W,W,W,T},
    {T,W,G,G,G,G,G,G,G,G,T,T,W,T,T,T},
    {T,W,W,W,W,W,W,W,W,W,W,W,W,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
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
    {T,C,B,B,B,B,B,B,B,B,B,B,B,C,T,T},
    {T,C,B,B,B,B,B,B,B,B,B,B,B,C,T,T},
    {T,C,B,B,B,B,B,B,B,B,B,B,B,C,T,T},
    {T,C,B,B,B,B,B,B,B,B,B,B,B,C,T,T},
    {T,C,B,B,B,B,B,B,B,B,B,B,B,C,T,T},
    {T,C,B,B,B,B,B,B,B,B,B,B,B,C,T,T},
    {T,C,B,B,B,B,B,B,B,B,B,B,B,C,T,T},
    {T,C,B,B,B,B,B,B,B,B,B,B,B,C,T,T},
    {T,C,C,C,C,C,C,C,C,C,C,C,C,C,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T},
    {T,T,T,T,T,T,T,T,T,T,T,T,T,T,T,T}
};
