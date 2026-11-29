#include "desktop.h"
#include "../memory/heap.h"
#include "../memory/pmm.h"
#include "../graphics/icons.h"

static OSState os_state = OOBE_STEP_WELCOME;

static Window windows[MAX_WINDOWS];
static int num_windows = 6;
static int active_win_idx = 0;
static MouseState last_mouse;
static int is_dragging = 0;
static int drag_offset_x = 0;
static int drag_offset_y = 0;

/* System Tray Popover State (0 = None, 1 = Brightness, 2 = Volume, 3 = Wi-Fi, 4 = Storage) */
static int active_popover = 0;

/* OOBE User & Device Input State */
static char oobe_name[32] = "Pravin Kumar";
static int oobe_name_len = 12;
static char oobe_email[48] = "pravin@zeno-os.net";
static int oobe_email_len = 18;
static char oobe_device[32] = "Zeno-Laptop-Pro";
static int oobe_device_len = 15;
static int oobe_active_field = 0; /* 0 = Name, 1 = Email, 2 = Device */

/* OOBE Wi-Fi State */
static int oobe_selected_wifi = 0;
static char oobe_wifi_pass[32] = "zeno2026";
static int oobe_wifi_pass_len = 8;
static int oobe_wifi_pass_active = 0;

/* OOBE Provisioning State */
static int oobe_provision_pct = 15;

/* =========================================================================
   APPLICATION 0: THIS PC
   ========================================================================= */
static void render_this_pc(Window* win) {
    int cx = win->x + 14;
    int cy = win->y + 38;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* Storage Devices Section */
    fb_draw_string(cx, cy, "Storage Devices & Partitions", current_theme.accent);
    fb_draw_rect(cx, cy + 18, win->width - 28, 1, current_theme.card_border);

    /* Drive C: Zeno_OS (System) */
    int d1_y = cy + 28;
    fb_draw_icon_16(cx + 4, d1_y + 4, icon_disk_16);
    fb_draw_string(cx + 26, d1_y, "Zeno System (C:)", current_theme.text_primary);
    fb_draw_string(cx + 26, d1_y + 16, "55.6 GB free of 64.0 GB • ZenoFS", current_theme.text_muted);
    /* Storage bar */
    fb_draw_rect(cx + 26, d1_y + 34, 220, 8, RGB(30, 41, 59));
    fb_draw_rect(cx + 26, d1_y + 34, 30, 8, current_theme.accent);

    /* Drive D: NVMe Fast SSD */
    int d2_y = cy + 76;
    fb_draw_icon_16(cx + 4, d2_y + 4, icon_disk_16);
    fb_draw_string(cx + 26, d2_y, "Fast NVMe SSD (D:)", current_theme.text_primary);
    fb_draw_string(cx + 26, d2_y + 16, "384 GB free of 512 GB • High-Speed", current_theme.text_muted);
    fb_draw_rect(cx + 26, d2_y + 34, 220, 8, RGB(30, 41, 59));
    fb_draw_rect(cx + 26, d2_y + 34, 55, 8, current_theme.accent_glow);

    /* Drive E: USB Media */
    int d3_y = cy + 124;
    fb_draw_icon_16(cx + 4, d3_y + 4, icon_disk_16);
    fb_draw_string(cx + 26, d3_y, "USB Removable (E:)", current_theme.text_primary);
    fb_draw_string(cx + 26, d3_y + 16, "31.9 GB free of 32.0 GB • FAT32 (Active)", current_theme.text_muted);
    fb_draw_rect(cx + 26, d3_y + 34, 220, 8, RGB(30, 41, 59));
    fb_draw_rect(cx + 26, d3_y + 34, 10, 8, current_theme.accent);

    /* System Specifications Card */
    int spec_y = cy + 172;
    fb_draw_string(cx, spec_y, "Device Specifications", current_theme.accent_glow);
    fb_draw_rect(cx, spec_y + 18, win->width - 28, 1, current_theme.card_border);

    fb_draw_string(cx + 4, spec_y + 26, "Device Name: ", current_theme.text_muted);
    fb_draw_string(cx + 110, spec_y + 26, oobe_device, current_theme.text_primary);

    fb_draw_string(cx + 4, spec_y + 44, "Processor:   ", current_theme.text_muted);
    fb_draw_string(cx + 110, spec_y + 44, "x86-64 Dual-Core @ 3.20 GHz", current_theme.text_secondary);

    fb_draw_string(cx + 4, spec_y + 62, "Installed RAM:", current_theme.text_muted);
    fb_draw_string(cx + 110, spec_y + 62, "16.0 GB DDR4/DDR5 (High-Bandwidth)", current_theme.text_secondary);

    fb_draw_string(cx + 4, spec_y + 80, "System Type: ", current_theme.text_muted);
    fb_draw_string(cx + 110, spec_y + 80, "64-bit Long Mode Monolithic Kernel", current_theme.accent);
}

/* =========================================================================
   APPLICATION 1: RECYCLE BIN
   ========================================================================= */
static int bin_empty = 0;

static void render_recycle_bin(Window* win) {
    int cx = win->x + 14;
    int cy = win->y + 38;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* Action Toolbar */
    fb_draw_rect(cx, cy, 140, 26, current_theme.accent);
    fb_draw_string(cx + 10, cy + 6, "[ Empty Bin ]", RGB(255, 255, 255));

    fb_draw_rect(cx + 150, cy, 150, 26, RGB(30, 41, 59));
    fb_draw_rect_outline(cx + 150, cy, 150, 26, current_theme.card_border, 1);
    fb_draw_string(cx + 162, cy + 6, "[ Restore All ]", current_theme.text_primary);

    int list_y = cy + 40;
    fb_draw_rect(cx, list_y, win->width - 28, 1, current_theme.card_border);

    if (bin_empty) {
        fb_draw_string(cx + 10, list_y + 30, "The Recycle Bin is empty.", current_theme.text_muted);
        fb_draw_string(cx + 10, list_y + 50, "Zero deleted files on this device.", current_theme.text_secondary);
    } else {
        fb_draw_string(cx + 4, list_y + 10, "Name                    Size       Deleted Date", current_theme.accent);
        fb_draw_rect(cx, list_y + 28, win->width - 28, 1, current_theme.card_border);

        fb_draw_string(cx + 4, list_y + 36, "bootstrap_setup.log     12.4 KB    Today, 10:14 AM", current_theme.text_primary);
        fb_draw_string(cx + 4, list_y + 54, "old_kernel_config.bak    4.2 KB    Today, 10:10 AM", current_theme.text_primary);
        fb_draw_string(cx + 4, list_y + 72, "firmware_cache.tmp      1.4 MB     Today, 09:55 AM", current_theme.text_primary);
        fb_draw_string(cx + 4, list_y + 90, "temp_download.iso      42.0 MB     Today, 09:40 AM", current_theme.text_primary);

        fb_draw_string(cx + 4, list_y + 120, "Total: 4 items (43.4 MB in Recycle Bin)", current_theme.accent_glow);
    }
}

static void on_click_recycle_bin(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 38 && rel_y <= 64) {
        if (rel_x >= 14 && rel_x <= 154) {
            bin_empty = 1;
        } else if (rel_x >= 164 && rel_x <= 314) {
            bin_empty = 1;
        }
    }
}

/* =========================================================================
   APPLICATION 2: NOTEPAD (INTERACTIVE TEXT EDITOR)
   ========================================================================= */
#define NOTEPAD_MAX 1024
static char notepad_text[NOTEPAD_MAX] = "Welcome to Zeno~OS Notepad!\n\nThis is an interactive text editor running bare-metal on x86-64.\nYou can type with your keyboard, add notes, and save documents.\n\nCreated for: ";
static int notepad_len = 0;
static const char* notepad_status_msg = "Ready";

static void notepad_init_text(void) {
    if (notepad_len == 0) {
        int i = 0;
        while (notepad_text[i]) i++;
        notepad_len = i;
        /* Append user name */
        int u = 0;
        while (oobe_name[u] && notepad_len < NOTEPAD_MAX - 10) {
            notepad_text[notepad_len++] = oobe_name[u++];
        }
        notepad_text[notepad_len++] = '\n';
        notepad_text[notepad_len] = 0;
    }
}

static void render_notepad(Window* win) {
    notepad_init_text();

    int cx = win->x + 8;
    int cy = win->y + 36;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, RGB(14, 16, 26));

    /* Menu / Action Toolbar */
    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, 26, RGB(22, 25, 42));
    fb_draw_string(cx + 4, win->y + 36, "File   Edit   Format   View   Help", current_theme.text_muted);

    /* Quick Action Buttons on right */
    int btn_new_x = win->x + win->width - 160;
    fb_draw_rect(btn_new_x, win->y + 33, 65, 20, RGB(36, 42, 68));
    fb_draw_string(btn_new_x + 8, win->y + 36, "[ New ]", current_theme.text_secondary);

    int btn_save_x = win->x + win->width - 85;
    fb_draw_rect(btn_save_x, win->y + 33, 72, 20, current_theme.accent);
    fb_draw_string(btn_save_x + 8, win->y + 36, "[ Save ]", RGB(255, 255, 255));

    /* Editor Text Area */
    int text_y = cy + 28;
    int line_x = cx + 8;
    int curr_y = text_y;

    int line_num = 1;
    char lbuf[8];
    lbuf[0] = '1'; lbuf[1] = ' '; lbuf[2] = '|'; lbuf[3] = ' '; lbuf[4] = 0;
    fb_draw_string(line_x, curr_y, lbuf, current_theme.accent_glow);
    line_x += 32;

    for (int i = 0; i < notepad_len; i++) {
        if (notepad_text[i] == '\n') {
            curr_y += 18;
            line_x = cx + 8;
            line_num++;
            lbuf[0] = (char)('0' + (line_num % 10));
            lbuf[1] = ' '; lbuf[2] = '|'; lbuf[3] = ' '; lbuf[4] = 0;
            fb_draw_string(line_x, curr_y, lbuf, current_theme.accent_glow);
            line_x += 32;
        } else {
            fb_draw_char(line_x, curr_y, notepad_text[i], current_theme.text_primary, ICON_TRANSPARENT);
            line_x += 8;
        }
    }

    /* Blinking Cursor */
    fb_draw_rect(line_x, curr_y + 2, 2, 14, current_theme.accent);

    /* Status Bar at bottom */
    int sb_y = win->y + win->height - 22;
    fb_draw_rect(win->x + 2, sb_y, win->width - 4, 20, RGB(18, 20, 34));
    fb_draw_rect(win->x + 2, sb_y, win->width - 4, 1, current_theme.card_border);
    fb_draw_string(cx + 8, sb_y + 3, notepad_status_msg, current_theme.accent_glow);
    fb_draw_string(win->x + win->width - 180, sb_y + 3, "UTF-8 • Windows (CRLF)", current_theme.text_muted);
}

static void on_key_notepad(Window* win, char c) {
    (void)win;
    if (c == '\b') {
        if (notepad_len > 0) {
            notepad_len--;
            notepad_text[notepad_len] = 0;
        }
    } else if (c == '\n') {
        if (notepad_len < NOTEPAD_MAX - 2) {
            notepad_text[notepad_len++] = '\n';
            notepad_text[notepad_len] = 0;
        }
    } else if (c >= 32 && c <= 126 && notepad_len < NOTEPAD_MAX - 2) {
        notepad_text[notepad_len++] = c;
        notepad_text[notepad_len] = 0;
    }
}

static void on_click_notepad(Window* win, int rel_x, int rel_y) {
    if (rel_y >= 30 && rel_y <= 55) {
        if (rel_x >= win->width - 160 && rel_x <= win->width - 95) {
            /* Clear */
            notepad_len = 0;
            notepad_text[0] = 0;
            notepad_status_msg = "New Document Created";
        } else if (rel_x >= win->width - 85 && rel_x <= win->width - 10) {
            notepad_status_msg = "Saved to ZenoFS (C:\\Notes\\doc.txt)";
        }
    }
}

/* =========================================================================
   APPLICATION 3: MICROSOFT EDGE BROWSER
   ========================================================================= */
static const char* edge_url = "https://zeno-search.net/web";
static const char* edge_search_query = "Next-Generation 64-bit Operating Systems";

static void render_edge(Window* win) {
    int cx = win->x + 8;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, RGB(15, 17, 30));

    /* Edge Tab Bar */
    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, 30, RGB(22, 25, 42));
    /* Tab 1 Active */
    fb_draw_rect(cx, win->y + 32, 220, 28, RGB(15, 17, 30));
    fb_draw_rect(cx, win->y + 32, 220, 2, current_theme.accent);
    fb_draw_icon_16(cx + 6, win->y + 38, icon_edge_16);
    fb_draw_string(cx + 26, win->y + 38, "Zeno Search - Home", current_theme.text_primary);
    fb_draw_string(cx + 200, win->y + 38, "x", current_theme.text_muted);

    /* New Tab [+] */
    fb_draw_string(cx + 230, win->y + 38, "+", current_theme.text_muted);

    /* Navigation / Address Bar */
    int nav_y = win->y + 62;
    fb_draw_rect(win->x + 2, nav_y, win->width - 4, 36, RGB(18, 21, 36));
    fb_draw_rect(win->x + 2, nav_y + 35, win->width - 4, 1, current_theme.card_border);

    fb_draw_string(cx + 4, nav_y + 10, "<   >   R", current_theme.text_secondary);

    /* URL Box */
    int url_x = cx + 80;
    int url_w = win->width - 150;
    fb_draw_rect(url_x, nav_y + 6, url_w, 24, RGB(10, 12, 22));
    fb_draw_rect_outline(url_x, nav_y + 6, url_w, 24, current_theme.accent, 1);
    fb_draw_string(url_x + 10, nav_y + 10, edge_url, current_theme.text_secondary);

    /* Web Content Page */
    int web_y = nav_y + 46;
    fb_draw_rect(cx, web_y, win->width - 16, win->height - 110, RGB(12, 14, 24));

    /* Logo in web page */
    int logo_y = web_y + 24;
    fb_draw_gradient_h((win->width - 260) / 2 + win->x, logo_y, 260, 4, current_theme.accent, current_theme.accent_glow);
    fb_draw_string((win->width - 120) / 2 + win->x, logo_y + 10, "Zeno Search", current_theme.accent);
    fb_draw_string((win->width - 190) / 2 + win->x, logo_y + 28, "Powered by Microsoft Edge Engine", current_theme.text_muted);

    /* Search Input Box */
    int search_y = logo_y + 54;
    int search_w = win->width > 600 ? 500 : win->width - 60;
    int search_x = (win->width - search_w) / 2 + win->x;
    fb_draw_rect(search_x, search_y, search_w, 36, RGB(22, 26, 44));
    fb_draw_rect_outline(search_x, search_y, search_w, 36, current_theme.accent_glow, 1);
    fb_draw_string(search_x + 14, search_y + 10, edge_search_query, current_theme.text_primary);
    fb_draw_rect(search_x + search_w - 75, search_y + 4, 70, 28, current_theme.accent);
    fb_draw_string(search_x + search_w - 65, search_y + 10, "Search", RGB(255, 255, 255));

    /* Quick Bookmark Cards */
    int bm_y = search_y + 52;
    int bw = (win->width - 70) / 4;
    if (bw > 120) bw = 120;

    int bx1 = cx + 10;
    fb_draw_rect(bx1, bm_y, bw, 48, RGB(22, 26, 44));
    fb_draw_rect_outline(bx1, bm_y, bw, 48, current_theme.card_border, 1);
    fb_draw_string(bx1 + 10, bm_y + 8, "GitHub", current_theme.accent);
    fb_draw_string(bx1 + 10, bm_y + 26, "Code Hub", current_theme.text_muted);

    int bx2 = bx1 + bw + 12;
    fb_draw_rect(bx2, bm_y, bw, 48, RGB(22, 26, 44));
    fb_draw_rect_outline(bx2, bm_y, bw, 48, current_theme.card_border, 1);
    fb_draw_string(bx2 + 10, bm_y + 8, "Zeno Docs", current_theme.accent_glow);
    fb_draw_string(bx2 + 10, bm_y + 26, "Kernel API", current_theme.text_muted);

    int bx3 = bx2 + bw + 12;
    fb_draw_rect(bx3, bm_y, bw, 48, RGB(22, 26, 44));
    fb_draw_rect_outline(bx3, bm_y, bw, 48, current_theme.card_border, 1);
    fb_draw_string(bx3 + 10, bm_y + 8, "Tech News", current_theme.accent);
    fb_draw_string(bx3 + 10, bm_y + 26, "Updates", current_theme.text_muted);

    int bx4 = bx3 + bw + 12;
    fb_draw_rect(bx4, bm_y, bw, 48, RGB(22, 26, 44));
    fb_draw_rect_outline(bx4, bm_y, bw, 48, current_theme.card_border, 1);
    fb_draw_string(bx4 + 10, bm_y + 8, "Wikipedia", current_theme.accent_glow);
    fb_draw_string(bx4 + 10, bm_y + 26, "Articles", current_theme.text_muted);
}

static void on_click_edge(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 170 && rel_y <= 220) {
        if (rel_x >= 18 && rel_x <= 138) {
            edge_url = "https://github.com/zeno-os";
            edge_search_query = "GitHub - Zeno~OS Sovereign Kernel";
        } else if (rel_x >= 150 && rel_x <= 270) {
            edge_url = "https://docs.zeno-os.net/uefi";
            edge_search_query = "Zeno~OS UEFI Bootloader Architecture";
        } else if (rel_x >= 282 && rel_x <= 402) {
            edge_url = "https://news.ycombinator.com";
            edge_search_query = "Hacker News - Operating Systems";
        } else if (rel_x >= 414 && rel_x <= 534) {
            edge_url = "https://en.wikipedia.org/wiki/Operating_system";
            edge_search_query = "Operating System - Wikipedia";
        }
    }
}

/* =========================================================================
   APPLICATION 4: ZENO AI COPILOT
   ========================================================================= */
static const char* ai_response_text = "ZENO AI Copilot Online.\nDual-color theme active. All system drivers green.\nHardware accelerators and storage partitions online.";

static void render_ai(Window* win) {
    int cx = win->x + 12;
    int cy = win->y + 38;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* AI Header Card with Cyan-Purple Gradient */
    fb_draw_gradient_h(cx, cy, win->width - 24, 48, current_theme.accent, current_theme.accent_glow);
    fb_draw_icon_24(cx + 12, cy + 12, icon_ai_24);
    fb_draw_string(cx + 46, cy + 10, "ZENO AI Copilot", RGB(10, 11, 20));
    fb_draw_string(cx + 46, cy + 28, "Active • Long Mode Hardware Interfacing", RGB(20, 22, 40));

    /* Dialogue Box */
    int box_y = cy + 58;
    fb_draw_rect(cx, box_y, win->width - 24, 76, RGB(12, 14, 26));
    fb_draw_rect_outline(cx, box_y, win->width - 24, 76, current_theme.card_border, 1);
    fb_draw_string(cx + 10, box_y + 10, ai_response_text, current_theme.text_secondary);

    /* Action Buttons */
    int btn_y = box_y + 86;
    fb_draw_rect(cx, btn_y, 140, 32, current_theme.accent);
    fb_draw_string(cx + 14, btn_y + 8, "[ Diagnostic ]", RGB(10, 11, 20));

    fb_draw_rect(cx + 150, btn_y, 140, 32, RGB(26, 16, 42));
    fb_draw_rect_outline(cx + 150, btn_y, 140, 32, current_theme.accent_glow, 1);
    fb_draw_string(cx + 162, btn_y + 8, "[ Optimize RAM ]", current_theme.text_primary);

    fb_draw_rect(cx + 300, btn_y, 140, 32, RGB(20, 24, 40));
    fb_draw_rect_outline(cx + 300, btn_y, 140, 32, current_theme.card_border, 1);
    fb_draw_string(cx + 314, btn_y + 8, "[ Architecture ]", current_theme.text_primary);
}

static void on_click_ai(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 182 && rel_y <= 214) {
        if (rel_x >= 12 && rel_x <= 152) {
            ai_response_text = "Diagnostic: 64-bit CPU Ring 0 active.\nGOP Display running 32-bpp double-buffered.\nZero hardware faults detected.";
        } else if (rel_x >= 162 && rel_x <= 302) {
            ai_response_text = "RAM Optimization: Heap compacted.\nPhysical memory bitmap defragmented.\nAvailable: 15.9 GB.";
        } else if (rel_x >= 312 && rel_x <= 452) {
            ai_response_text = "Architecture: Independent UEFI Bootloader ->\nx86-64 Long Mode Kernel -> Double-buffered GUI.\nZero dependencies on Linux or Limine.";
        }
    }
}

/* =========================================================================
   APPLICATION 5: TERMINAL
   ========================================================================= */
#define TERM_MAX_LINES 14
#define TERM_LINE_LEN  64
static char term_lines[TERM_MAX_LINES][TERM_LINE_LEN];
static int term_num_lines = 0;
static char term_input[TERM_LINE_LEN];
static int term_input_len = 0;

static void term_add_line(const char* text) {
    if (term_num_lines < TERM_MAX_LINES) {
        int i = 0;
        while (text[i] && i < TERM_LINE_LEN - 1) {
            term_lines[term_num_lines][i] = text[i];
            i++;
        }
        term_lines[term_num_lines][i] = 0;
        term_num_lines++;
    } else {
        for (int row = 0; row < TERM_MAX_LINES - 1; row++) {
            for (int col = 0; col < TERM_LINE_LEN; col++) {
                term_lines[row][col] = term_lines[row + 1][col];
            }
        }
        int i = 0;
        while (text[i] && i < TERM_LINE_LEN - 1) {
            term_lines[TERM_MAX_LINES - 1][i] = text[i];
            i++;
        }
        term_lines[TERM_MAX_LINES - 1][i] = 0;
    }
}

static void term_execute_cmd(void) {
    if (term_input_len == 0) return;

    char cmd_echo[TERM_LINE_LEN];
    cmd_echo[0] = '>'; cmd_echo[1] = ' ';
    int p = 0;
    while (p < term_input_len && p < TERM_LINE_LEN - 3) {
        cmd_echo[p + 2] = term_input[p];
        p++;
    }
    cmd_echo[p + 2] = 0;
    term_add_line(cmd_echo);

    if (term_input[0] == 'h' && term_input[1] == 'e') {
        term_add_line("Commands: sysinfo, uname, mem, edge, notepad, thispc, wifi, clear");
    } else if (term_input[0] == 's' && term_input[1] == 'y') {
        term_add_line("OS: Zeno~OS 64-bit (Sovereign Kernel)");
        term_add_line("Graphics: Direct Framebuffer GOP (Double-buffered)");
        term_add_line("Theme: Electric Cyan & Neon Purple");
    } else if (term_input[0] == 'e' && term_input[1] == 'd') {
        desktop_open_window(3);
        term_add_line("Launched Microsoft Edge.");
    } else if (term_input[0] == 'n' && term_input[1] == 'o') {
        desktop_open_window(2);
        term_add_line("Launched Notepad.");
    } else if (term_input[0] == 't' && term_input[1] == 'h') {
        desktop_open_window(0);
        term_add_line("Opened This PC.");
    } else if (term_input[0] == 'w' && term_input[1] == 'i') {
        term_add_line("Wi-Fi: Connected to ZenoNet-5G (1200 Mbps)");
    } else if (term_input[0] == 'c' && term_input[1] == 'l') {
        term_num_lines = 0;
    } else {
        term_add_line("Type 'help' for available commands.");
    }

    term_input_len = 0;
    term_input[0] = 0;
}

static void render_terminal(Window* win) {
    int cx = win->x + 8;
    int cy = win->y + 36;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, RGB(8, 10, 18));

    for (int i = 0; i < term_num_lines; i++) {
        uint32_t color = (term_lines[i][0] == '>') ? current_theme.accent : current_theme.text_secondary;
        fb_draw_string(cx, cy + (i * 18), term_lines[i], color);
    }

    int prompt_y = cy + (term_num_lines * 18);
    fb_draw_string(cx, prompt_y, "zeno@pc:~$ ", current_theme.accent_glow);
    fb_draw_string(cx + 88, prompt_y, term_input, current_theme.text_primary);
    fb_draw_rect(cx + 88 + (term_input_len * 8), prompt_y + 2, 8, 14, current_theme.accent);
}

static void on_key_terminal(Window* win, char c) {
    (void)win;
    if (c == '\n') {
        term_execute_cmd();
    } else if (c == '\b') {
        if (term_input_len > 0) {
            term_input_len--;
            term_input[term_input_len] = 0;
        }
    } else if (c >= 32 && c <= 126 && term_input_len < TERM_LINE_LEN - 2) {
        term_input[term_input_len++] = c;
        term_input[term_input_len] = 0;
    }
}

/* =========================================================================
   OOBE SETUP WIZARD (OUT-OF-BOX EXPERIENCE)
   ========================================================================= */
static void render_oobe(void) {
    int sw = fb_get_width();
    int sh = fb_get_height();

    /* Deep Obsidian Space Background */
    fb_clear(RGB(9, 10, 20));

    /* Subtle Dual-Tone Grid */
    for (int y = 0; y < sh; y += 40) {
        fb_draw_rect(0, y, sw, 1, RGB(16, 20, 36));
    }
    for (int x = 0; x < sw; x += 40) {
        fb_draw_rect(x, 0, 1, sh, RGB(16, 20, 36));
    }

    /* Central Glass Wizard Card */
    int card_w = sw > 780 ? 720 : sw - 40;
    int card_h = sh > 540 ? 480 : sh - 40;
    int card_x = (sw - card_w) / 2;
    int card_y = (sh - card_h) / 2;

    /* Card Glow & Border */
    fb_draw_rect(card_x + 6, card_y + 6, card_w, card_h, RGB(0, 0, 0));
    fb_draw_rect(card_x, card_y, card_w, card_h, RGB(16, 18, 32));
    fb_draw_rect_outline(card_x, card_y, card_w, card_h, RGB(36, 42, 68), 1);
    /* Top Dual-Tone Gradient Bar */
    fb_draw_gradient_h(card_x, card_y, card_w, 4, current_theme.accent, current_theme.accent_glow);

    if (os_state == OOBE_STEP_WELCOME) {
        /* -------------------------------------------------------------
           STAGE 1: WELCOME SCREEN (ANIMATED PLANETARY LOGO)
           ------------------------------------------------------------- */
        int cy = card_y + 40;

        /* Large Planetary Logo */
        fb_draw_icon_24((card_w - 48) / 2 + card_x - 12, cy, icon_zeno_logo_24);

        /* Welcome Title with Dual-Tone Glow */
        int title_y = cy + 44;
        fb_draw_string((card_w - 180) / 2 + card_x, title_y, "Welcome to Zeno~OS", current_theme.accent);
        fb_draw_string((card_w - 320) / 2 + card_x, title_y + 24, "Next-Generation 64-Bit Sovereign Operating System", current_theme.text_secondary);

        /* Feature Pillars */
        int feat_y = title_y + 70;
        int fw = (card_w - 80) / 3;

        /* Pillar 1: Kernel */
        int f1_x = card_x + 28;
        fb_draw_rect(f1_x, feat_y, fw, 120, RGB(22, 26, 46));
        fb_draw_rect_outline(f1_x, feat_y, fw, 120, current_theme.card_border, 1);
        fb_draw_rect(f1_x, feat_y, fw, 2, current_theme.accent);
        fb_draw_string(f1_x + 12, feat_y + 14, "Native x86-64", current_theme.accent);
        fb_draw_string(f1_x + 12, feat_y + 36, "Custom monolithic", current_theme.text_secondary);
        fb_draw_string(f1_x + 12, feat_y + 54, "kernel with zero", current_theme.text_muted);
        fb_draw_string(f1_x + 12, feat_y + 72, "Linux or GRUB code.", current_theme.text_muted);

        /* Pillar 2: Graphics */
        int f2_x = f1_x + fw + 12;
        fb_draw_rect(f2_x, feat_y, fw, 120, RGB(22, 26, 46));
        fb_draw_rect_outline(f2_x, feat_y, fw, 120, current_theme.card_border, 1);
        fb_draw_rect(f2_x, feat_y, fw, 2, current_theme.accent_glow);
        fb_draw_string(f2_x + 12, feat_y + 14, "Dual-Tone GUI", current_theme.accent_glow);
        fb_draw_string(f2_x + 12, feat_y + 36, "Hardware GOP 32-bpp", current_theme.text_secondary);
        fb_draw_string(f2_x + 12, feat_y + 54, "double-buffered", current_theme.text_muted);
        fb_draw_string(f2_x + 12, feat_y + 72, "window compositor.", current_theme.text_muted);

        /* Pillar 3: Apps */
        int f3_x = f2_x + fw + 12;
        fb_draw_rect(f3_x, feat_y, fw, 120, RGB(22, 26, 46));
        fb_draw_rect_outline(f3_x, feat_y, fw, 120, current_theme.card_border, 1);
        fb_draw_rect(f3_x, feat_y, fw, 2, current_theme.accent);
        fb_draw_string(f3_x + 12, feat_y + 14, "Edge & Tools", current_theme.accent);
        fb_draw_string(f3_x + 12, feat_y + 36, "This PC, Notepad,", current_theme.text_secondary);
        fb_draw_string(f3_x + 12, feat_y + 54, "Edge Browser, and", current_theme.text_muted);
        fb_draw_string(f3_x + 12, feat_y + 72, "Neural AI Copilot.", current_theme.text_muted);

        /* Primary Button: Get Started */
        int btn_w = 220;
        int btn_h = 44;
        int btn_x = (card_w - btn_w) / 2 + card_x;
        int btn_y = card_y + card_h - 70;

        fb_draw_gradient_h(btn_x, btn_y, btn_w, btn_h, current_theme.accent, current_theme.accent_glow);
        fb_draw_string(btn_x + 46, btn_y + 14, "Get Started  ->", RGB(10, 11, 20));

    } else if (os_state == OOBE_STEP_ACCOUNT) {
        /* -------------------------------------------------------------
           STAGE 2: ACCOUNT & DEVICE SETUP
           ------------------------------------------------------------- */
        int cx = card_x + 40;
        int cy = card_y + 30;

        /* Step Indicator */
        fb_draw_string(cx, cy, "STEP 1 OF 3 • PERSONALIZATION", current_theme.accent_glow);
        fb_draw_string(cx, cy + 22, "Who is going to use this PC?", current_theme.text_primary);
        fb_draw_string(cx, cy + 44, "Set up your Zeno ID profile and give your physical device a name.", current_theme.text_muted);

        /* Field 1: User Name */
        int f1_y = cy + 76;
        fb_draw_string(cx, f1_y, "Full Name", current_theme.text_secondary);
        int input_w = card_w - 80;
        fb_draw_rect(cx, f1_y + 20, input_w, 36, RGB(24, 28, 48));
        uint32_t b1 = (oobe_active_field == 0) ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, f1_y + 20, input_w, 36, b1, (oobe_active_field == 0) ? 2 : 1);
        fb_draw_string(cx + 12, f1_y + 30, oobe_name, current_theme.text_primary);
        if (oobe_active_field == 0) fb_draw_rect(cx + 12 + (oobe_name_len * 8), f1_y + 28, 2, 18, current_theme.accent);

        /* Field 2: Email */
        int f2_y = f1_y + 68;
        fb_draw_string(cx, f2_y, "Email Address", current_theme.text_secondary);
        fb_draw_rect(cx, f2_y + 20, input_w, 36, RGB(24, 28, 48));
        uint32_t b2 = (oobe_active_field == 1) ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, f2_y + 20, input_w, 36, b2, (oobe_active_field == 1) ? 2 : 1);
        fb_draw_string(cx + 12, f2_y + 30, oobe_email, current_theme.text_primary);
        if (oobe_active_field == 1) fb_draw_rect(cx + 12 + (oobe_email_len * 8), f2_y + 28, 2, 18, current_theme.accent);

        /* Field 3: Device Name */
        int f3_y = f2_y + 68;
        fb_draw_string(cx, f3_y, "Device Name (Network Hostname)", current_theme.text_secondary);
        fb_draw_rect(cx, f3_y + 20, input_w, 36, RGB(24, 28, 48));
        uint32_t b3 = (oobe_active_field == 2) ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, f3_y + 20, input_w, 36, b3, (oobe_active_field == 2) ? 2 : 1);
        fb_draw_string(cx + 12, f3_y + 30, oobe_device, current_theme.text_primary);
        if (oobe_active_field == 2) fb_draw_rect(cx + 12 + (oobe_device_len * 8), f3_y + 28, 2, 18, current_theme.accent);

        /* Navigation Buttons */
        int btn_y = card_y + card_h - 60;
        fb_draw_rect(cx, btn_y, 110, 38, RGB(30, 36, 60));
        fb_draw_rect_outline(cx, btn_y, 110, 38, current_theme.card_border, 1);
        fb_draw_string(cx + 22, btn_y + 11, "<- Back", current_theme.text_secondary);

        int next_w = 210;
        int next_x = card_x + card_w - 40 - next_w;
        fb_draw_gradient_h(next_x, btn_y, next_w, 38, current_theme.accent, current_theme.accent_glow);
        fb_draw_string(next_x + 22, btn_y + 11, "Next: Connect Wi-Fi ->", RGB(10, 11, 20));

    } else if (os_state == OOBE_STEP_WIFI) {
        /* -------------------------------------------------------------
           STAGE 3: WI-FI NETWORK SELECTION
           ------------------------------------------------------------- */
        int cx = card_x + 40;
        int cy = card_y + 30;

        fb_draw_string(cx, cy, "STEP 2 OF 3 • NETWORK CONNECTION", current_theme.accent_glow);
        fb_draw_string(cx, cy + 22, "Connect to a Wireless Network", current_theme.text_primary);
        fb_draw_string(cx, cy + 44, "Select your Wi-Fi network to enable internet access and dependency downloads.", current_theme.text_muted);

        /* Network List */
        const char* nets[4] = {
            "ZenoNet-5G (Secured • 1200 Mbps • Strongest Signal)",
            "CyberMesh-Optic (Secured • 850 Mbps)",
            "Starlink-Node-84 (Secured • 400 Mbps)",
            "Home_Office_WiFi (Secured • 150 Mbps)"
        };

        int list_y = cy + 74;
        for (int k = 0; k < 4; k++) {
            int ny = list_y + (k * 40);
            int is_sel = (oobe_selected_wifi == k);

            fb_draw_rect(cx, ny, card_w - 80, 34, is_sel ? RGB(26, 32, 56) : RGB(20, 24, 40));
            fb_draw_rect_outline(cx, ny, card_w - 80, 34, is_sel ? current_theme.accent : current_theme.card_border, is_sel ? 2 : 1);

            fb_draw_icon_16(cx + 10, ny + 9, icon_wifi_16);
            fb_draw_string(cx + 34, ny + 9, nets[k], is_sel ? current_theme.text_primary : current_theme.text_secondary);

            if (is_sel) {
                fb_draw_string(cx + card_w - 170, ny + 9, "[ Selected ]", current_theme.accent);
            }
        }

        /* Password Field */
        int pass_y = list_y + 175;
        fb_draw_string(cx, pass_y, "Network Security Password", current_theme.text_secondary);
        fb_draw_rect(cx, pass_y + 20, card_w - 80, 36, RGB(24, 28, 48));
        uint32_t pb = oobe_wifi_pass_active ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, pass_y + 20, card_w - 80, 36, pb, oobe_wifi_pass_active ? 2 : 1);

        /* Masked password */
        char mask_buf[34];
        for (int p = 0; p < oobe_wifi_pass_len && p < 32; p++) mask_buf[p] = '*';
        mask_buf[oobe_wifi_pass_len] = 0;
        fb_draw_string(cx + 12, pass_y + 30, mask_buf, current_theme.accent);
        if (oobe_wifi_pass_active) fb_draw_rect(cx + 12 + (oobe_wifi_pass_len * 8), pass_y + 28, 2, 18, current_theme.accent_glow);

        /* Navigation Buttons */
        int btn_y = card_y + card_h - 60;
        fb_draw_rect(cx, btn_y, 110, 38, RGB(30, 36, 60));
        fb_draw_rect_outline(cx, btn_y, 110, 38, current_theme.card_border, 1);
        fb_draw_string(cx + 22, btn_y + 11, "<- Back", current_theme.text_secondary);

        int next_w = 230;
        int next_x = card_x + card_w - 40 - next_w;
        fb_draw_gradient_h(next_x, btn_y, next_w, 38, current_theme.accent, current_theme.accent_glow);
        fb_draw_string(next_x + 18, btn_y + 11, "Connect & Install ->", RGB(10, 11, 20));

    } else if (os_state == OOBE_STEP_INSTALL) {
        /* -------------------------------------------------------------
           STAGE 4: INSTALLATION & PROVISIONING (MICROSOFT EDGE)
           ------------------------------------------------------------- */
        int cx = card_x + 40;
        int cy = card_y + 36;

        fb_draw_string(cx, cy, "FINAL STEP • SYSTEM PROVISIONING", current_theme.accent_glow);
        fb_draw_string(cx, cy + 24, "Installing Dependencies & Microsoft Edge", current_theme.text_primary);
        fb_draw_string(cx, cy + 46, "Configuring system services, browser engine, and desktop applications.", current_theme.text_muted);

        /* Checklist of Dependencies */
        int chk_y = cy + 80;
        const char* tasks[5] = {
            "[x] Initializing 64-bit Long Mode Kernel & APIC Timers",
            "[x] Configuring UEFI GOP High-DPI Dual-Tone Compositor",
            "[x] Provisioning Storage Drivers & File System Cache",
            "[x] Downloading & Installing Microsoft Edge Web Engine",
            "[x] Finalizing Desktop Environment & Applications"
        };

        for (int t = 0; t < 5; t++) {
            int ty = chk_y + (t * 28);
            fb_draw_string(cx + 8, ty, tasks[t], (t <= 3 || oobe_provision_pct >= 80) ? current_theme.text_secondary : current_theme.text_muted);
        }

        /* Large Animated Progress Bar */
        int bar_y = chk_y + 160;
        int bar_w = card_w - 80;
        fb_draw_string(cx, bar_y - 20, "Progress: Installing Edge & System Core (100%)", current_theme.accent);
        fb_draw_rect(cx, bar_y, bar_w, 14, RGB(24, 28, 48));
        fb_draw_rect_outline(cx, bar_y, bar_w, 14, current_theme.card_border, 1);
        fb_draw_gradient_h(cx, bar_y, (bar_w * oobe_provision_pct) / 100, 14, current_theme.accent, current_theme.accent_glow);

        /* Enter Desktop Button */
        int btn_y = card_y + card_h - 60;
        int btn_w = 240;
        int btn_x = (card_w - btn_w) / 2 + card_x;

        fb_draw_gradient_h(btn_x, btn_y, btn_w, 38, current_theme.accent, current_theme.accent_glow);
        fb_draw_string(btn_x + 40, btn_y + 11, "Enter Desktop ->", RGB(10, 11, 20));
    }

    /* Draw Mouse Cursor */
    fb_draw_cursor(last_mouse.x, last_mouse.y);

    /* Push frame */
    fb_swap_buffers();
}

static void on_click_oobe(int mx, int my) {
    int sw = fb_get_width();
    int sh = fb_get_height();

    int card_w = sw > 780 ? 720 : sw - 40;
    int card_h = sh > 540 ? 480 : sh - 40;
    int card_x = (sw - card_w) / 2;
    int card_y = (sh - card_h) / 2;

    if (os_state == OOBE_STEP_WELCOME) {
        int btn_w = 220;
        int btn_h = 44;
        int btn_x = (card_w - btn_w) / 2 + card_x;
        int btn_y = card_y + card_h - 70;

        if (mx >= btn_x && mx <= btn_x + btn_w && my >= btn_y && my <= btn_y + btn_h) {
            os_state = OOBE_STEP_ACCOUNT;
        }
    } else if (os_state == OOBE_STEP_ACCOUNT) {
        int cx = card_x + 40;
        int cy = card_y + 30;
        int input_w = card_w - 80;

        /* Field 1 */
        int f1_y = cy + 96;
        if (mx >= cx && mx <= cx + input_w && my >= f1_y && my <= f1_y + 36) {
            oobe_active_field = 0;
        }
        /* Field 2 */
        int f2_y = f1_y + 68;
        if (mx >= cx && mx <= cx + input_w && my >= f2_y && my <= f2_y + 36) {
            oobe_active_field = 1;
        }
        /* Field 3 */
        int f3_y = f2_y + 68;
        if (mx >= cx && mx <= cx + input_w && my >= f3_y && my <= f3_y + 36) {
            oobe_active_field = 2;
        }

        /* Buttons */
        int btn_y = card_y + card_h - 60;
        if (mx >= cx && mx <= cx + 110 && my >= btn_y && my <= btn_y + 38) {
            os_state = OOBE_STEP_WELCOME;
        }
        int next_w = 210;
        int next_x = card_x + card_w - 40 - next_w;
        if (mx >= next_x && mx <= next_x + next_w && my >= btn_y && my <= btn_y + 38) {
            os_state = OOBE_STEP_WIFI;
        }
    } else if (os_state == OOBE_STEP_WIFI) {
        int cx = card_x + 40;
        int cy = card_y + 30;
        int list_y = cy + 74;

        for (int k = 0; k < 4; k++) {
            int ny = list_y + (k * 40);
            if (mx >= cx && mx <= cx + card_w - 80 && my >= ny && my <= ny + 34) {
                oobe_selected_wifi = k;
            }
        }

        int pass_y = list_y + 195;
        if (mx >= cx && mx <= cx + card_w - 80 && my >= pass_y && my <= pass_y + 36) {
            oobe_wifi_pass_active = 1;
        }

        int btn_y = card_y + card_h - 60;
        if (mx >= cx && mx <= cx + 110 && my >= btn_y && my <= btn_y + 38) {
            os_state = OOBE_STEP_ACCOUNT;
        }
        int next_w = 230;
        int next_x = card_x + card_w - 40 - next_w;
        if (mx >= next_x && mx <= next_x + next_w && my >= btn_y && my <= btn_y + 38) {
            os_state = OOBE_STEP_INSTALL;
            oobe_provision_pct = 100;
        }
    } else if (os_state == OOBE_STEP_INSTALL) {
        int btn_y = card_y + card_h - 60;
        int btn_w = 240;
        int btn_x = (card_w - btn_w) / 2 + card_x;

        if (mx >= btn_x && mx <= btn_x + btn_w && my >= btn_y && my <= btn_y + 38) {
            os_state = DESKTOP_ACTIVE;
        }
    }
}

static void on_key_oobe(char c) {
    if (os_state == OOBE_STEP_WELCOME) {
        if (c == '\n' || c == ' ') {
            os_state = OOBE_STEP_ACCOUNT;
        }
    } else if (os_state == OOBE_STEP_ACCOUNT) {
        if (c == '\t') {
            oobe_active_field = (oobe_active_field + 1) % 3;
            return;
        }
        if (c == '\n') {
            if (oobe_active_field < 2) oobe_active_field++;
            else os_state = OOBE_STEP_WIFI;
            return;
        }

        char* target = (oobe_active_field == 0) ? oobe_name : (oobe_active_field == 1 ? oobe_email : oobe_device);
        int* len = (oobe_active_field == 0) ? &oobe_name_len : (oobe_active_field == 1 ? &oobe_email_len : &oobe_device_len);
        int max_l = (oobe_active_field == 1) ? 46 : 30;

        if (c == '\b') {
            if (*len > 0) {
                (*len)--;
                target[*len] = 0;
            }
        } else if (c >= 32 && c <= 126 && *len < max_l) {
            target[(*len)++] = c;
            target[*len] = 0;
        }
    } else if (os_state == OOBE_STEP_WIFI) {
        if (c == '\n') {
            os_state = OOBE_STEP_INSTALL;
            oobe_provision_pct = 100;
            return;
        }
        if (c == '\b') {
            if (oobe_wifi_pass_len > 0) {
                oobe_wifi_pass_len--;
                oobe_wifi_pass[oobe_wifi_pass_len] = 0;
            }
        } else if (c >= 32 && c <= 126 && oobe_wifi_pass_len < 30) {
            oobe_wifi_pass[oobe_wifi_pass_len++] = c;
            oobe_wifi_pass[oobe_wifi_pass_len] = 0;
        }
    } else if (os_state == OOBE_STEP_INSTALL) {
        if (c == '\n' || c == ' ') {
            os_state = DESKTOP_ACTIVE;
        }
    }
}

/* =========================================================================
   DESKTOP INITIALIZATION & EVENT LOOP
   ========================================================================= */
void desktop_init(void) {
    /* 0: This PC */
    windows[0].id = 0;
    windows[0].title = "This PC - Drives & Hardware";
    windows[0].x = 40;
    windows[0].y = 45;
    windows[0].width = 520;
    windows[0].height = 370;
    windows[0].is_minimized = 0;
    windows[0].icon = icon_this_pc_24;
    windows[0].render = render_this_pc;
    windows[0].on_click = 0;
    windows[0].on_key = 0;

    /* 1: Recycle Bin */
    windows[1].id = 1;
    windows[1].title = "Recycle Bin";
    windows[1].x = 180;
    windows[1].y = 110;
    windows[1].width = 480;
    windows[1].height = 290;
    windows[1].is_minimized = 1;
    windows[1].icon = icon_recycle_bin_24;
    windows[1].render = render_recycle_bin;
    windows[1].on_click = on_click_recycle_bin;
    windows[1].on_key = 0;

    /* 2: Notepad (Open side-by-side) */
    windows[2].id = 2;
    windows[2].title = "Notepad - Untitled";
    windows[2].x = 580;
    windows[2].y = 55;
    windows[2].width = 580;
    windows[2].height = 370;
    windows[2].is_minimized = 0;
    windows[2].icon = icon_notepad_24;
    windows[2].render = render_notepad;
    windows[2].on_click = on_click_notepad;
    windows[2].on_key = on_key_notepad;

    /* 3: Microsoft Edge */
    windows[3].id = 3;
    windows[3].title = "Microsoft Edge";
    windows[3].x = 120;
    windows[3].y = 60;
    windows[3].width = 680;
    windows[3].height = 430;
    windows[3].is_minimized = 1;
    windows[3].icon = icon_edge_24;
    windows[3].render = render_edge;
    windows[3].on_click = on_click_edge;
    windows[3].on_key = 0;

    /* 4: ZENO AI */
    windows[4].id = 4;
    windows[4].title = "ZENO AI Neural Copilot";
    windows[4].x = 220;
    windows[4].y = 100;
    windows[4].width = 520;
    windows[4].height = 320;
    windows[4].is_minimized = 1;
    windows[4].icon = icon_ai_24;
    windows[4].render = render_ai;
    windows[4].on_click = on_click_ai;
    windows[4].on_key = 0;

    /* 5: Terminal */
    windows[5].id = 5;
    windows[5].title = "Zeno Terminal";
    windows[5].x = 140;
    windows[5].y = 70;
    windows[5].width = 540;
    windows[5].height = 350;
    windows[5].is_minimized = 1;
    windows[5].icon = icon_terminal_24;
    windows[5].render = render_terminal;
    windows[5].on_click = 0;
    windows[5].on_key = on_key_terminal;

    active_win_idx = 0;

    term_add_line("Zeno~OS 64-bit Terminal Initialized.");
    term_add_line("Type 'help' to see system commands.");
}

void desktop_open_window(int id) {
    for (int i = 0; i < num_windows; i++) {
        if (windows[i].id == id) {
            windows[i].is_minimized = 0;
            active_win_idx = i;
            return;
        }
    }
}

OSState desktop_get_os_state(void) {
    return os_state;
}

void desktop_set_os_state(OSState state) {
    os_state = state;
}

void desktop_handle_key(char c) {
    if (os_state != DESKTOP_ACTIVE) {
        on_key_oobe(c);
        return;
    }

    if (active_win_idx >= 0 && active_win_idx < num_windows) {
        if (windows[active_win_idx].on_key != 0) {
            windows[active_win_idx].on_key(&windows[active_win_idx], c);
        }
    }
}

void desktop_update_mouse(MouseState mouse) {
    if (os_state != DESKTOP_ACTIVE) {
        if (mouse.left_btn && !last_mouse.left_btn) {
            on_click_oobe(mouse.x, mouse.y);
        }
        last_mouse = mouse;
        return;
    }

    /* Handle drag */
    if (is_dragging && mouse.left_btn) {
        windows[active_win_idx].x = mouse.x - drag_offset_x;
        windows[active_win_idx].y = mouse.y - drag_offset_y;
        if (windows[active_win_idx].x < 0) windows[active_win_idx].x = 0;
        if (windows[active_win_idx].y < 30) windows[active_win_idx].y = 30;
    } else if (!mouse.left_btn) {
        is_dragging = 0;
    }

    /* Left click down */
    if (mouse.left_btn && !last_mouse.left_btn) {
        int sw = fb_get_width();

        /* Check System Tray Popover Click */
        if (active_popover != 0) {
            int pop_x = sw - 230;
            int pop_y = 32;

            if (active_popover == 1) { /* Brightness */
                /* Minus btn */
                if (mouse.x >= pop_x + 12 && mouse.x <= pop_x + 40 && mouse.y >= pop_y + 36 && mouse.y <= pop_y + 60) {
                    fb_set_brightness(fb_get_brightness() - 10);
                    last_mouse = mouse; return;
                }
                /* Plus btn */
                if (mouse.x >= pop_x + 160 && mouse.x <= pop_x + 188 && mouse.y >= pop_y + 36 && mouse.y <= pop_y + 60) {
                    fb_set_brightness(fb_get_brightness() + 10);
                    last_mouse = mouse; return;
                }
            } else if (active_popover == 2) { /* Volume */
                if (mouse.x >= pop_x + 12 && mouse.x <= pop_x + 40 && mouse.y >= pop_y + 36 && mouse.y <= pop_y + 60) {
                    fb_set_volume(fb_get_volume() - 10);
                    last_mouse = mouse; return;
                }
                if (mouse.x >= pop_x + 160 && mouse.x <= pop_x + 188 && mouse.y >= pop_y + 36 && mouse.y <= pop_y + 60) {
                    fb_set_volume(fb_get_volume() + 10);
                    last_mouse = mouse; return;
                }
            }

            /* Click outside closes popover */
            if (mouse.x < pop_x || mouse.x > pop_x + 220 || mouse.y < pop_y || mouse.y > pop_y + 80) {
                active_popover = 0;
            }
        }

        /* Check Top System Tray Icons */
        if (mouse.y >= 0 && mouse.y <= 30) {
            int right_x = sw - 280;
            if (mouse.x >= right_x + 115 && mouse.x < right_x + 138) {
                /* Storage click */
                active_popover = (active_popover == 4) ? 0 : 4;
                last_mouse = mouse; return;
            }
            if (mouse.x >= right_x + 140 && mouse.x < right_x + 160) {
                /* Wi-Fi click */
                active_popover = (active_popover == 3) ? 0 : 3;
                last_mouse = mouse; return;
            }
            if (mouse.x >= right_x + 164 && mouse.x < right_x + 184) {
                /* Audio click */
                active_popover = (active_popover == 2) ? 0 : 2;
                last_mouse = mouse; return;
            }
            if (mouse.x >= right_x + 188 && mouse.x < right_x + 208) {
                /* Brightness click */
                active_popover = (active_popover == 1) ? 0 : 1;
                last_mouse = mouse; return;
            }
        }

        /* Check Desktop Shortcut Icons on the left */
        if (mouse.x >= 8 && mouse.x <= 76) {
            if (mouse.y >= 45 && mouse.y < 105) { desktop_open_window(0); last_mouse = mouse; return; } /* This PC */
            if (mouse.y >= 109 && mouse.y < 169) { desktop_open_window(1); last_mouse = mouse; return; } /* Recycle Bin */
            if (mouse.y >= 173 && mouse.y < 233) { desktop_open_window(2); last_mouse = mouse; return; } /* Notepad */
            if (mouse.y >= 237 && mouse.y < 297) { desktop_open_window(3); last_mouse = mouse; return; } /* Edge */
            if (mouse.y >= 301 && mouse.y < 361) { desktop_open_window(4); last_mouse = mouse; return; } /* AI */
            if (mouse.y >= 365 && mouse.y < 425) { desktop_open_window(5); last_mouse = mouse; return; } /* Terminal */
        }

        /* Check Bottom Dock Click */
        int dock_w = 400;
        int dock_h = 56;
        int dock_x = (sw - dock_w) / 2;
        int dock_y = fb_get_height() - dock_h - 10;

        if (mouse.x >= dock_x && mouse.x < dock_x + dock_w && mouse.y >= dock_y && mouse.y < dock_y + dock_h) {
            int slot = (mouse.x - (dock_x + 16)) / 62;
            if (slot >= 0 && slot < num_windows) {
                desktop_open_window(slot);
            }
            last_mouse = mouse;
            return;
        }

        /* Check Windows (Front to Back) */
        for (int i = num_windows - 1; i >= 0; i--) {
            Window* win = &windows[i];
            if (win->is_minimized) continue;

            if (mouse.x >= win->x && mouse.x < win->x + win->width &&
                mouse.y >= win->y && mouse.y < win->y + win->height) {

                active_win_idx = i;

                /* Close Button [X] */
                if (mouse.x >= win->x + win->width - 24 && mouse.x < win->x + win->width - 8 &&
                    mouse.y >= win->y + 6 && mouse.y < win->y + 22) {
                    win->is_minimized = 1;
                    last_mouse = mouse;
                    return;
                }

                /* Drag Title Bar */
                if (mouse.y < win->y + 30) {
                    is_dragging = 1;
                    drag_offset_x = mouse.x - win->x;
                    drag_offset_y = mouse.y - win->y;
                    last_mouse = mouse;
                    return;
                }

                /* Window Content Click */
                if (win->on_click != 0) {
                    win->on_click(win, mouse.x - win->x, mouse.y - win->y);
                }
                last_mouse = mouse;
                return;
            }
        }
    }

    last_mouse = mouse;
}

void desktop_render(void) {
    if (os_state != DESKTOP_ACTIVE) {
        render_oobe();
        return;
    }

    int sw = fb_get_width();
    int sh = fb_get_height();

    /* 1. Wallpaper: Deep Obsidian Space with subtle matrix grid */
    fb_clear(current_theme.bg_dark);

    for (int y = 30; y < sh; y += 40) {
        fb_draw_rect(0, y, sw, 1, RGB(16, 20, 34));
    }
    for (int x = 0; x < sw; x += 40) {
        fb_draw_rect(x, 30, 1, sh - 30, RGB(16, 20, 34));
    }

    /* 2. Desktop Shortcuts on Left */
    int icon_x = 14;
    int icon_y = 48;

    fb_draw_icon_24(icon_x + 8, icon_y, icon_this_pc_24);
    fb_draw_string(icon_x + 4, icon_y + 28, "This PC", current_theme.text_primary);

    fb_draw_icon_24(icon_x + 8, icon_y + 64, icon_recycle_bin_24);
    fb_draw_string(icon_x - 4, icon_y + 92, "Recycle Bin", current_theme.text_secondary);

    fb_draw_icon_24(icon_x + 8, icon_y + 128, icon_notepad_24);
    fb_draw_string(icon_x + 4, icon_y + 156, "Notepad", current_theme.text_primary);

    fb_draw_icon_24(icon_x + 8, icon_y + 192, icon_edge_24);
    fb_draw_string(icon_x + 8, icon_y + 220, "Edge", current_theme.text_secondary);

    fb_draw_icon_24(icon_x + 8, icon_y + 256, icon_ai_24);
    fb_draw_string(icon_x + 2, icon_y + 284, "ZENO AI", current_theme.accent_glow);

    fb_draw_icon_24(icon_x + 8, icon_y + 320, icon_terminal_24);
    fb_draw_string(icon_x, icon_y + 348, "Terminal", current_theme.text_secondary);

    /* 3. Inactive Windows */
    for (int i = 0; i < num_windows; i++) {
        if (i == active_win_idx) continue;
        Window* win = &windows[i];
        if (win->is_minimized) continue;

        fb_draw_rect(win->x + 4, win->y + 4, win->width, win->height, RGB(0, 0, 0));
        fb_draw_rect(win->x, win->y, win->width, win->height, current_theme.card_bg);
        fb_draw_rect_outline(win->x, win->y, win->width, win->height, current_theme.card_border, 1);

        /* Title Bar */
        fb_draw_rect(win->x, win->y, win->width, 30, RGB(22, 25, 42));
        if (win->icon != 0) {
            fb_draw_icon_16(win->x + 6, win->y + 7, (const uint32_t(*)[16])win->icon);
        }
        fb_draw_string(win->x + 28, win->y + 8, win->title, current_theme.text_muted);

        /* Close Button [x] */
        fb_draw_rect(win->x + win->width - 24, win->y + 7, 16, 16, RGB(239, 68, 68));
        fb_draw_string(win->x + win->width - 20, win->y + 7, "x", RGB(255, 255, 255));

        if (win->render != 0) win->render(win);
    }

    /* 4. Active Window */
    if (active_win_idx >= 0 && active_win_idx < num_windows) {
        Window* win = &windows[active_win_idx];
        if (!win->is_minimized) {
            fb_draw_rect(win->x + 6, win->y + 6, win->width, win->height, RGB(0, 0, 0));
            fb_draw_rect(win->x, win->y, win->width, win->height, current_theme.card_bg);
            fb_draw_rect_outline(win->x, win->y, win->width, win->height, current_theme.accent, 2);

            /* Title Bar with Dual-Tone Gradient Line */
            fb_draw_rect(win->x, win->y, win->width, 30, current_theme.dock_bg);
            fb_draw_gradient_h(win->x, win->y + 28, win->width, 2, current_theme.accent, current_theme.accent_glow);

            if (win->icon != 0) {
                fb_draw_icon_16(win->x + 6, win->y + 7, (const uint32_t(*)[16])win->icon);
            }
            fb_draw_string(win->x + 28, win->y + 8, win->title, current_theme.text_primary);

            /* Close Button [x] */
            fb_draw_rect(win->x + win->width - 24, win->y + 7, 16, 16, RGB(239, 68, 68));
            fb_draw_string(win->x + win->width - 20, win->y + 7, "x", RGB(255, 255, 255));

            if (win->render != 0) win->render(win);
        }
    }

    /* 5. Top Taskbar / Status Bar */
    fb_draw_rect(0, 0, sw, 30, RGB(12, 14, 26));
    fb_draw_gradient_h(0, 29, sw, 1, current_theme.accent, current_theme.accent_glow);

    /* Left: Planetary Logo + Brand */
    fb_draw_icon_16(8, 7, (const uint32_t(*)[16])icon_zeno_logo_24);
    fb_draw_string(30, 8, "Zeno~OS", current_theme.accent);

    /* Active Window Title */
    if (active_win_idx >= 0 && active_win_idx < num_windows && !windows[active_win_idx].is_minimized) {
        fb_draw_string(96, 8, "|", current_theme.card_border);
        fb_draw_string(108, 8, windows[active_win_idx].title, current_theme.text_secondary);
    }

    /* Right System Tray: Storage, Wi-Fi, Audio, Brightness, Battery, Clock */
    int right_x = sw - 280;
    fb_draw_icon_16(right_x + 115, 7, icon_disk_16);
    fb_draw_icon_16(right_x + 140, 7, icon_wifi_16);
    fb_draw_icon_16(right_x + 164, 7, icon_audio_16);
    fb_draw_icon_16(right_x + 188, 7, icon_brightness_16);
    fb_draw_icon_16(right_x + 212, 7, icon_battery_16);
    fb_draw_string(right_x + 234, 8, "10:30", current_theme.text_primary);

    /* 6. System Tray Popovers */
    if (active_popover != 0) {
        int pop_x = sw - 230;
        int pop_y = 34;

        if (active_popover == 1) {
            /* Brightness Popover */
            fb_draw_rect(pop_x, pop_y, 220, 72, RGB(20, 24, 42));
            fb_draw_rect_outline(pop_x, pop_y, 220, 72, current_theme.accent, 1);
            fb_draw_string(pop_x + 12, pop_y + 10, "Display Brightness", current_theme.text_primary);

            /* Slider Bar */
            fb_draw_rect(pop_x + 12, pop_y + 36, 26, 24, current_theme.accent);
            fb_draw_string(pop_x + 20, pop_y + 40, "-", RGB(10, 11, 20));

            int b_val = fb_get_brightness();
            fb_draw_rect(pop_x + 44, pop_y + 42, 110, 12, RGB(30, 36, 60));
            fb_draw_rect(pop_x + 44, pop_y + 42, (110 * b_val) / 100, 12, current_theme.accent);

            fb_draw_rect(pop_x + 160, pop_y + 36, 26, 24, current_theme.accent);
            fb_draw_string(pop_x + 168, pop_y + 40, "+", RGB(10, 11, 20));

            char bp[8];
            bp[0] = (char)('0' + (b_val / 10));
            bp[1] = (char)('0' + (b_val % 10));
            bp[2] = '%'; bp[3] = 0;
            fb_draw_string(pop_x + 192, pop_y + 40, bp, current_theme.text_secondary);

        } else if (active_popover == 2) {
            /* Volume Popover */
            fb_draw_rect(pop_x, pop_y, 220, 72, RGB(20, 24, 42));
            fb_draw_rect_outline(pop_x, pop_y, 220, 72, current_theme.accent_glow, 1);
            fb_draw_string(pop_x + 12, pop_y + 10, "Master Volume", current_theme.text_primary);

            fb_draw_rect(pop_x + 12, pop_y + 36, 26, 24, current_theme.accent_glow);
            fb_draw_string(pop_x + 20, pop_y + 40, "-", RGB(10, 11, 20));

            int v_val = fb_get_volume();
            fb_draw_rect(pop_x + 44, pop_y + 42, 110, 12, RGB(30, 36, 60));
            fb_draw_rect(pop_x + 44, pop_y + 42, (110 * v_val) / 100, 12, current_theme.accent_glow);

            fb_draw_rect(pop_x + 160, pop_y + 36, 26, 24, current_theme.accent_glow);
            fb_draw_string(pop_x + 168, pop_y + 40, "+", RGB(10, 11, 20));

            char vp[8];
            vp[0] = (char)('0' + (v_val / 10));
            vp[1] = (char)('0' + (v_val % 10));
            vp[2] = '%'; vp[3] = 0;
            fb_draw_string(pop_x + 192, pop_y + 40, vp, current_theme.text_secondary);

        } else if (active_popover == 3) {
            /* Wi-Fi Details Popover */
            fb_draw_rect(pop_x - 40, pop_y, 260, 80, RGB(20, 24, 42));
            fb_draw_rect_outline(pop_x - 40, pop_y, 260, 80, current_theme.accent, 1);
            fb_draw_string(pop_x - 28, pop_y + 10, "Wi-Fi: Connected", current_theme.accent);
            fb_draw_string(pop_x - 28, pop_y + 28, "Network: ZenoNet-5G (1200M)", current_theme.text_primary);
            fb_draw_string(pop_x - 28, pop_y + 46, "IPv4: 192.168.1.105", current_theme.text_secondary);
            fb_draw_string(pop_x - 28, pop_y + 62, "Internet: High-Speed Active", current_theme.text_muted);

        } else if (active_popover == 4) {
            /* Storage Details Popover */
            fb_draw_rect(pop_x - 40, pop_y, 260, 80, RGB(20, 24, 42));
            fb_draw_rect_outline(pop_x - 40, pop_y, 260, 80, current_theme.accent_glow, 1);
            fb_draw_string(pop_x - 28, pop_y + 10, "Connected Storage: 3 Drives", current_theme.accent_glow);
            fb_draw_string(pop_x - 28, pop_y + 28, "C: Zeno System (64 GB)", current_theme.text_primary);
            fb_draw_string(pop_x - 28, pop_y + 46, "D: NVMe Fast SSD (512 GB)", current_theme.text_secondary);
            fb_draw_string(pop_x - 28, pop_y + 62, "E: USB Media (32 GB)", current_theme.text_muted);
        }
    }

    /* 7. Bottom Dock */
    int dock_w = 400;
    int dock_h = 56;
    int dock_x = (sw - dock_w) / 2;
    int dock_y = sh - dock_h - 10;

    fb_draw_rect(dock_x, dock_y, dock_w, dock_h, RGB(14, 16, 28));
    fb_draw_rect_outline(dock_x, dock_y, dock_w, dock_h, current_theme.card_border, 1);
    fb_draw_gradient_h(dock_x + 4, dock_y + 1, dock_w - 8, 1, current_theme.accent, current_theme.accent_glow);

    const uint32_t (*dock_icons[6])[24] = {
        icon_this_pc_24,
        icon_recycle_bin_24,
        icon_notepad_24,
        icon_edge_24,
        icon_ai_24,
        icon_terminal_24
    };

    for (int k = 0; k < 6; k++) {
        int app_ix = dock_x + 18 + (k * 62);
        int app_iy = dock_y + 16;
        fb_draw_icon_24(app_ix, app_iy, dock_icons[k]);

        if (k < num_windows && !windows[k].is_minimized) {
            uint32_t dot_color = (k == active_win_idx) ? current_theme.accent : current_theme.accent_glow;
            fb_draw_rect(app_ix + 10, dock_y + dock_h - 6, 4, 4, dot_color);
        }
    }

    /* 8. Draw Cursor */
    fb_draw_cursor(last_mouse.x, last_mouse.y);

    /* 9. Push to display */
    fb_swap_buffers();
}
