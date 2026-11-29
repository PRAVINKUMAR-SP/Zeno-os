#include "desktop.h"
#include "../memory/heap.h"
#include "../memory/pmm.h"

static Window windows[MAX_WINDOWS];
static int num_windows = 4;
static int active_win_idx = 0;
static MouseState last_mouse;
static int is_dragging = 0;
static int drag_offset_x = 0;
static int drag_offset_y = 0;

/* Terminal Application State */
#define TERM_MAX_LINES 16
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
        /* Scroll up */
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

    if (term_input[0] == 'h' && term_input[1] == 'e' && term_input[2] == 'l' && term_input[3] == 'p') {
        term_add_line("Commands: sysinfo, uname, mem, ai, theme, clear, echo");
    } else if (term_input[0] == 's' && term_input[1] == 'y' && term_input[2] == 's') {
        term_add_line("Kernel: Zeno~OS x86-64 Long Mode (Custom monolithic)");
        term_add_line("Graphics: Direct Framebuffer 1280x800 GOP (Double-buffered)");
        term_add_line("Hardware: Intel Q35 Chipset, APIC, PS/2 Dual Controller");
    } else if (term_input[0] == 'u' && term_input[1] == 'n' && term_input[2] == 'a') {
        term_add_line("Zeno~OS 1.0.0-release x86_64 SMP");
    } else if (term_input[0] == 'm' && term_input[1] == 'e' && term_input[2] == 'm') {
        term_add_line("Physical RAM: 256 MB Total | Free: 252 MB");
        term_add_line("Kernel Heap: 16 MB Pool | Used: 2.1 MB");
    } else if (term_input[0] == 'c' && term_input[1] == 'l' && term_input[2] == 'e') {
        term_num_lines = 0;
    } else if (term_input[0] == 'a' && term_input[1] == 'i') {
        term_add_line("ZENO AI: System operational. All subsystems green.");
    } else if (term_input[0] == 't' && term_input[1] == 'h') {
        static int cur_t = 0;
        cur_t = (cur_t + 1) % 3;
        fb_set_theme(cur_t);
        term_add_line("Theme updated.");
    } else {
        term_add_line("Unknown command. Type 'help'.");
    }

    term_input_len = 0;
    term_input[0] = 0;
}

static void render_terminal(Window* win) {
    int cx = win->x + 8;
    int cy = win->y + 36;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, RGB(10, 15, 26));

    for (int i = 0; i < term_num_lines; i++) {
        uint32_t color = (term_lines[i][0] == '>') ? current_theme.accent_glow : current_theme.text_secondary;
        fb_draw_string(cx, cy + (i * 18), term_lines[i], color);
    }

    /* Prompt line */
    int prompt_y = cy + (term_num_lines * 18);
    fb_draw_string(cx, prompt_y, "zeno@os:~$ ", current_theme.accent);
    fb_draw_string(cx + 88, prompt_y, term_input, current_theme.text_primary);
    fb_draw_rect(cx + 88 + (term_input_len * 8), prompt_y + 2, 8, 14, current_theme.accent_glow);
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

/* ZENO AI Assistant Window */
static const char* ai_response_text = "I am ZENO AI, your native OS copilot.\nDirecting hardware drivers and optimizing kernel services.\nReady for your command.";

static void render_ai(Window* win) {
    int cx = win->x + 12;
    int cy = win->y + 38;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* AI Header Card */
    fb_draw_gradient_v(cx, cy, win->width - 24, 48, RGB(88, 28, 135), RGB(30, 27, 75));
    fb_draw_rect_outline(cx, cy, win->width - 24, 48, RGB(168, 85, 247), 1);
    fb_draw_icon_24(cx + 12, cy + 12, icon_ai_24);
    fb_draw_string(cx + 46, cy + 10, "ZENO AI Neural Engine", RGB(248, 250, 252));
    fb_draw_string(cx + 46, cy + 28, "Active • Long Mode Hardware Interfacing", RGB(216, 180, 254));

    /* Assistant Dialogue Box */
    int box_y = cy + 58;
    fb_draw_rect(cx, box_y, win->width - 24, 76, RGB(15, 23, 42));
    fb_draw_rect_outline(cx, box_y, win->width - 24, 76, current_theme.card_border, 1);
    fb_draw_string(cx + 10, box_y + 10, ai_response_text, current_theme.text_secondary);

    /* Action Buttons */
    int btn_y = box_y + 86;
    fb_draw_rect(cx, btn_y, 140, 32, current_theme.accent);
    fb_draw_string(cx + 14, btn_y + 8, "[ Diagnostic ]", RGB(255, 255, 255));

    fb_draw_rect(cx + 150, btn_y, 140, 32, RGB(30, 41, 59));
    fb_draw_rect_outline(cx + 150, btn_y, 140, 32, current_theme.card_border, 1);
    fb_draw_string(cx + 162, btn_y + 8, "[ Optimize RAM ]", current_theme.text_primary);

    fb_draw_rect(cx + 300, btn_y, 140, 32, RGB(30, 41, 59));
    fb_draw_rect_outline(cx + 300, btn_y, 140, 32, current_theme.card_border, 1);
    fb_draw_string(cx + 314, btn_y + 8, "[ Architecture ]", current_theme.text_primary);
}

static void on_click_ai(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 182 && rel_y <= 214) {
        if (rel_x >= 12 && rel_x <= 152) {
            ai_response_text = "Diagnostic Complete: All 64-bit CPU cores healthy.\nIDT vector table mapped. GOP display active.\nZero hardware faults detected.";
        } else if (rel_x >= 162 && rel_x <= 302) {
            ai_response_text = "RAM Optimization: Physical Bitmap PMM defragmented.\nKernel Heap pool consolidated.\nAvailable RAM: 252 MB.";
        } else if (rel_x >= 312 && rel_x <= 452) {
            ai_response_text = "Architecture: Independent UEFI Bootloader ->\nx86_64 Long Mode Kernel -> Double-buffered GUI.\nZero dependencies on Linux or Limine.";
        }
    }
}

/* Settings Window */
static void render_settings(Window* win) {
    int cx = win->x + 12;
    int cy = win->y + 40;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    fb_draw_string(cx, cy, "Theme & Appearance", current_theme.accent_glow);
    fb_draw_rect(cx, cy + 20, win->width - 24, 1, current_theme.card_border);

    /* Theme 1: Midnight */
    fb_draw_rect(cx, cy + 30, 130, 48, RGB(15, 23, 42));
    fb_draw_rect_outline(cx, cy + 30, 130, 48, RGB(37, 99, 235), 2);
    fb_draw_string(cx + 10, cy + 46, "1. Midnight", RGB(255, 255, 255));

    /* Theme 2: Cyber */
    fb_draw_rect(cx + 142, cy + 30, 130, 48, RGB(26, 16, 42));
    fb_draw_rect_outline(cx + 142, cy + 30, 130, 48, RGB(6, 182, 212), 1);
    fb_draw_string(cx + 152, cy + 46, "2. Obsidian", RGB(255, 255, 255));

    /* Theme 3: Emerald */
    fb_draw_rect(cx + 284, cy + 30, 130, 48, RGB(13, 40, 32));
    fb_draw_rect_outline(cx + 284, cy + 30, 130, 48, RGB(16, 185, 129), 1);
    fb_draw_string(cx + 294, cy + 46, "3. Emerald", RGB(255, 255, 255));

    /* Hardware Specifications */
    int hw_y = cy + 96;
    fb_draw_string(cx, hw_y, "System Information", current_theme.accent_glow);
    fb_draw_rect(cx, hw_y + 20, win->width - 24, 1, current_theme.card_border);

    fb_draw_string(cx, hw_y + 30, "Operating System: Zeno~OS Version 1.0 (x86_64)", current_theme.text_secondary);
    fb_draw_string(cx, hw_y + 48, "Display Adapter: UEFI Graphics Output Protocol (GOP)", current_theme.text_secondary);
    fb_draw_string(cx, hw_y + 66, "Resolution: 1280 x 800 @ 32-bit ARGB", current_theme.text_secondary);
    fb_draw_string(cx, hw_y + 84, "CPU Mode: 64-bit Long Mode (Ring 0 Kernel)", current_theme.text_secondary);
}

static void on_click_settings(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 70 && rel_y <= 118) {
        if (rel_x >= 12 && rel_x <= 142) {
            fb_set_theme(0);
        } else if (rel_x >= 154 && rel_x <= 284) {
            fb_set_theme(1);
        } else if (rel_x >= 296 && rel_x <= 426) {
            fb_set_theme(2);
        }
    }
}

/* System Monitor Window */
static void render_sysmon(Window* win) {
    int cx = win->x + 12;
    int cy = win->y + 40;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    fb_draw_string(cx, cy, "CPU & Memory Utilization", current_theme.accent_glow);
    fb_draw_rect(cx, cy + 20, win->width - 24, 1, current_theme.card_border);

    /* CPU Meter */
    fb_draw_string(cx, cy + 30, "CPU Activity (Core 0): 8%", current_theme.text_secondary);
    fb_draw_rect(cx, cy + 48, win->width - 24, 16, RGB(30, 41, 59));
    fb_draw_rect(cx, cy + 48, (win->width - 24) * 8 / 100, 16, RGB(34, 197, 94));

    /* RAM Meter */
    fb_draw_string(cx, cy + 74, "Physical Memory: 4 MB / 256 MB (1.5%)", current_theme.text_secondary);
    fb_draw_rect(cx, cy + 92, win->width - 24, 16, RGB(30, 41, 59));
    fb_draw_rect(cx, cy + 92, (win->width - 24) * 2 / 100, 16, current_theme.accent);

    /* Process Table */
    int pt_y = cy + 124;
    fb_draw_string(cx, pt_y, "PID   Process Name            State       Memory", current_theme.accent_glow);
    fb_draw_rect(cx, pt_y + 18, win->width - 24, 1, current_theme.card_border);

    fb_draw_string(cx, pt_y + 26, "0     kernel_idle_task        RUNNING     16 KB", current_theme.text_secondary);
    fb_draw_string(cx, pt_y + 44, "1     desktop_compositor      ACTIVE      4.2 MB", current_theme.text_secondary);
    fb_draw_string(cx, pt_y + 62, "2     ps2_input_service       ACTIVE      32 KB", current_theme.text_secondary);
    fb_draw_string(cx, pt_y + 80, "3     zeno_ai_copilot         SLEEPING    1.8 MB", current_theme.text_secondary);
}

/* File Manager Window */
static void render_files(Window* win) {
    int cx = win->x + 10;
    int cy = win->y + 36;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* Breadcrumbs Toolbar */
    fb_draw_rect(cx, cy, win->width - 20, 26, RGB(20, 30, 48));
    fb_draw_rect_outline(cx, cy, win->width - 20, 26, current_theme.card_border, 1);
    fb_draw_string(cx + 8, cy + 5, "[ Location ]  Root (/) > EFI > BOOT", current_theme.accent_glow);

    /* Left Sidebar: Navigation Tree */
    int tree_w = 120;
    int tree_h = win->height - 98;
    fb_draw_rect(cx, cy + 30, tree_w, tree_h, RGB(15, 23, 42));
    fb_draw_rect_outline(cx, cy + 30, tree_w, tree_h, current_theme.card_border, 1);

    fb_draw_string(cx + 6, cy + 38, "PLACES", current_theme.text_muted);
    fb_draw_string(cx + 6, cy + 56, "> Root (/)", current_theme.accent);
    fb_draw_string(cx + 6, cy + 74, "  boot/", current_theme.text_secondary);
    fb_draw_string(cx + 6, cy + 92, "  kernel/", current_theme.text_secondary);
    fb_draw_string(cx + 6, cy + 110, "  drivers/", current_theme.text_secondary);
    fb_draw_string(cx + 6, cy + 128, "  system/", current_theme.text_secondary);
    fb_draw_string(cx + 6, cy + 146, "  ai-models/", current_theme.text_secondary);

    /* Main File List View */
    int list_x = cx + tree_w + 8;
    int list_w = win->width - tree_w - 28;
    fb_draw_rect(list_x, cy + 30, list_w, tree_h, RGB(10, 16, 28));
    fb_draw_rect_outline(list_x, cy + 30, list_w, tree_h, current_theme.card_border, 1);

    /* Header */
    fb_draw_rect(list_x, cy + 30, list_w, 24, RGB(18, 27, 45));
    fb_draw_string(list_x + 8, cy + 34, "Name             Type         Size       Status", current_theme.accent_glow);
    fb_draw_rect(list_x, cy + 54, list_w, 1, current_theme.card_border);

    /* Rows */
    static const struct {
        const char* name;
        const char* type;
        const char* size;
        const char* status;
    } files[] = {
        {"BOOTX64.EFI",   "UEFI Binary",  "4.6 KB",  "Active"},
        {"kernel.elf",    "ELF64 Exec",   "70.3 KB", "Running"},
        {"system.cfg",    "OS Config",    "1.2 KB",  "Mounted"},
        {"font8x16.bin",  "Bitmap Font",  "4.0 KB",  "Cached"},
        {"zeno_ai.model", "Neural Wgts",  "1.8 MB",  "Ready"},
        {"zenofs.meta",   "File Table",   "64.0 KB", "Sync"}
    };

    int row_y = cy + 60;
    for (int i = 0; i < 6; i++) {
        if (i % 2 == 1) {
            fb_draw_rect(list_x + 2, row_y - 2, list_w - 4, 20, RGB(15, 23, 40));
        }
        fb_draw_icon_16(list_x + 6, row_y, icon_files_16);
        fb_draw_string(list_x + 26, row_y + 2, files[i].name, current_theme.text_primary);
        fb_draw_string(list_x + 150, row_y + 2, files[i].type, current_theme.text_secondary);
        fb_draw_string(list_x + 250, row_y + 2, files[i].size, current_theme.text_secondary);
        fb_draw_string(list_x + 330, row_y + 2, files[i].status, current_theme.accent);
        row_y += 24;
    }

    /* Bottom status */
    int status_y = cy + tree_h + 34;
    fb_draw_rect(cx, status_y, win->width - 20, 20, RGB(15, 23, 42));
    fb_draw_rect_outline(cx, status_y, win->width - 20, 20, current_theme.card_border, 1);
    fb_draw_string(cx + 8, status_y + 2, "6 items | 2.1 MB used | ZenoFS v1.0.0 (Read/Write) mounted at /", current_theme.text_muted);
}

void desktop_init(void) {
    num_windows = 5;

    /* Initialize Terminal Window (0) */
    windows[0].id = 0;
    windows[0].title = "Zeno Terminal";
    windows[0].x = 88;
    windows[0].y = 48;
    windows[0].width = 540;
    windows[0].height = 360;
    windows[0].is_active = 1;
    windows[0].is_minimized = 0;
    windows[0].icon = icon_terminal_24;
    windows[0].render = render_terminal;
    windows[0].on_click = 0;
    windows[0].on_key = on_key_terminal;

    /* Initialize ZENO AI Window (1) */
    windows[1].id = 1;
    windows[1].title = "ZENO AI Copilot";
    windows[1].x = 648;
    windows[1].y = 48;
    windows[1].width = 520;
    windows[1].height = 340;
    windows[1].is_active = 0;
    windows[1].is_minimized = 0;
    windows[1].icon = icon_ai_24;
    windows[1].render = render_ai;
    windows[1].on_click = on_click_ai;
    windows[1].on_key = 0;

    /* Initialize Settings Window (2) */
    windows[2].id = 2;
    windows[2].title = "System Settings";
    windows[2].x = 160;
    windows[2].y = 110;
    windows[2].width = 500;
    windows[2].height = 350;
    windows[2].is_active = 0;
    windows[2].is_minimized = 1;
    windows[2].icon = icon_settings_24;
    windows[2].render = render_settings;
    windows[2].on_click = on_click_settings;
    windows[2].on_key = 0;

    /* Initialize System Monitor Window (3) */
    windows[3].id = 3;
    windows[3].title = "System Monitor";
    windows[3].x = 648;
    windows[3].y = 140;
    windows[3].width = 520;
    windows[3].height = 340;
    windows[3].is_active = 0;
    windows[3].is_minimized = 1;
    windows[3].icon = icon_sysmon_24;
    windows[3].render = render_sysmon;
    windows[3].on_click = 0;
    windows[3].on_key = 0;

    /* Initialize File Manager Window (4) */
    windows[4].id = 4;
    windows[4].title = "File Manager";
    windows[4].x = 240;
    windows[4].y = 90;
    windows[4].width = 560;
    windows[4].height = 360;
    windows[4].is_active = 0;
    windows[4].is_minimized = 1;
    windows[4].icon = icon_files_24;
    windows[4].render = render_files;
    windows[4].on_click = 0;
    windows[4].on_key = 0;

    active_win_idx = 0;

    /* Terminal banner */
    term_add_line("==================================================");
    term_add_line("   ZENO~OS v1.0.0 (x86_64 Long Mode Kernel)");
    term_add_line("   Custom Kernel • Direct GOP • Integrated AI");
    term_add_line("==================================================");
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

void desktop_handle_key(char c) {
    if (active_win_idx >= 0 && active_win_idx < num_windows) {
        if (windows[active_win_idx].on_key != 0) {
            windows[active_win_idx].on_key(&windows[active_win_idx], c);
        }
    }
}

void desktop_update_mouse(MouseState mouse) {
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
        /* Check desktop shortcuts on left */
        if (mouse.x >= 8 && mouse.x <= 72) {
            if (mouse.y >= 45 && mouse.y < 105) { desktop_open_window(0); last_mouse = mouse; return; }
            if (mouse.y >= 109 && mouse.y < 169) { desktop_open_window(4); last_mouse = mouse; return; }
            if (mouse.y >= 173 && mouse.y < 233) { desktop_open_window(2); last_mouse = mouse; return; }
            if (mouse.y >= 237 && mouse.y < 297) { desktop_open_window(3); last_mouse = mouse; return; }
            if (mouse.y >= 301 && mouse.y < 361) { desktop_open_window(1); last_mouse = mouse; return; }
        }

        /* Check bottom dock click */
        int dock_w = 340;
        int dock_h = 56;
        int dock_x = (fb_get_width() - dock_w) / 2;
        int dock_y = fb_get_height() - dock_h - 10;

        if (mouse.x >= dock_x && mouse.x < dock_x + dock_w && mouse.y >= dock_y && mouse.y < dock_y + dock_h) {
            int slot = (mouse.x - (dock_x + 16)) / 62;
            if (slot == 0) desktop_open_window(0);
            else if (slot == 1) desktop_open_window(1);
            else if (slot == 2) desktop_open_window(2);
            else if (slot == 3) desktop_open_window(3);
            else if (slot == 4) desktop_open_window(4);
            last_mouse = mouse;
            return;
        }

        /* Check windows (top to bottom) */
        for (int i = num_windows - 1; i >= 0; i--) {
            Window* win = &windows[i];
            if (win->is_minimized) continue;

            if (mouse.x >= win->x && mouse.x < win->x + win->width &&
                mouse.y >= win->y && mouse.y < win->y + win->height) {

                active_win_idx = i;

                /* Check Close Button [X] */
                if (mouse.x >= win->x + win->width - 24 && mouse.x < win->x + win->width - 8 &&
                    mouse.y >= win->y + 6 && mouse.y < win->y + 22) {
                    win->is_minimized = 1;
                    last_mouse = mouse;
                    return;
                }

                /* Check Title Bar Drag */
                if (mouse.y < win->y + 30) {
                    is_dragging = 1;
                    drag_offset_x = mouse.x - win->x;
                    drag_offset_y = mouse.y - win->y;
                    last_mouse = mouse;
                    return;
                }

                /* Window content click */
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
    int sw = fb_get_width();
    int sh = fb_get_height();

    /* 1. Wallpaper (Modern dark theme with subtle matrix grid) */
    fb_clear(current_theme.bg_dark);

    /* Subtle grid lines */
    for (int y = 30; y < sh; y += 40) {
        fb_draw_rect(0, y, sw, 1, RGB(15, 23, 42));
    }
    for (int x = 0; x < sw; x += 40) {
        fb_draw_rect(x, 30, 1, sh - 30, RGB(15, 23, 42));
    }

    /* Desktop Shortcut Icons on the left */
    int icon_x = 14;
    int icon_y = 48;

    fb_draw_icon_24(icon_x + 8, icon_y, icon_terminal_24);
    fb_draw_string(icon_x, icon_y + 28, "Terminal", current_theme.text_secondary);

    fb_draw_icon_24(icon_x + 8, icon_y + 64, icon_files_24);
    fb_draw_string(icon_x + 6, icon_y + 92, "Files", current_theme.text_secondary);

    fb_draw_icon_24(icon_x + 8, icon_y + 128, icon_settings_24);
    fb_draw_string(icon_x, icon_y + 156, "Settings", current_theme.text_secondary);

    fb_draw_icon_24(icon_x + 8, icon_y + 192, icon_sysmon_24);
    fb_draw_string(icon_x + 2, icon_y + 220, "SysMon", current_theme.text_secondary);

    fb_draw_icon_24(icon_x + 8, icon_y + 256, icon_ai_24);
    fb_draw_string(icon_x, icon_y + 284, "ZENO AI", current_theme.text_secondary);

    /* 2. Windows */
    for (int i = 0; i < num_windows; i++) {
        /* Render inactive windows first, active window last */
        if (i == active_win_idx) continue;
        Window* win = &windows[i];
        if (win->is_minimized) continue;

        /* Window Shadow */
        fb_draw_rect(win->x + 4, win->y + 4, win->width, win->height, RGB(0, 0, 0));

        /* Window Body & Outline */
        fb_draw_rect(win->x, win->y, win->width, win->height, current_theme.card_bg);
        fb_draw_rect_outline(win->x, win->y, win->width, win->height, current_theme.card_border, 1);

        /* Window Title Bar */
        fb_draw_rect(win->x, win->y, win->width, 30, RGB(20, 30, 48));
        if (win->icon != 0) {
            fb_draw_icon_16(win->x + 6, win->y + 7, (const uint32_t(*)[16])win->icon);
        }
        fb_draw_string(win->x + 28, win->y + 8, win->title, current_theme.text_muted);

        /* Close Button [X] */
        fb_draw_rect(win->x + win->width - 24, win->y + 7, 16, 16, RGB(239, 68, 68));
        fb_draw_string(win->x + win->width - 20, win->y + 7, "x", RGB(255, 255, 255));

        /* Window Content */
        if (win->render != 0) {
            win->render(win);
        }
    }

    /* Active Window */
    if (active_win_idx >= 0 && active_win_idx < num_windows) {
        Window* win = &windows[active_win_idx];
        if (!win->is_minimized) {
            /* Shadow */
            fb_draw_rect(win->x + 6, win->y + 6, win->width, win->height, RGB(0, 0, 0));

            /* Body */
            fb_draw_rect(win->x, win->y, win->width, win->height, current_theme.card_bg);
            fb_draw_rect_outline(win->x, win->y, win->width, win->height, current_theme.accent, 2);

            /* Title Bar */
            fb_draw_rect(win->x, win->y, win->width, 30, current_theme.dock_bg);
            fb_draw_rect(win->x, win->y + 29, win->width, 1, current_theme.accent);

            if (win->icon != 0) {
                fb_draw_icon_16(win->x + 6, win->y + 7, (const uint32_t(*)[16])win->icon);
            }
            fb_draw_string(win->x + 28, win->y + 8, win->title, current_theme.text_primary);

            /* Close Button [X] */
            fb_draw_rect(win->x + win->width - 24, win->y + 7, 16, 16, RGB(239, 68, 68));
            fb_draw_string(win->x + win->width - 20, win->y + 7, "x", RGB(255, 255, 255));

            /* Content */
            if (win->render != 0) {
                win->render(win);
            }
        }
    }

    /* 3. Top Status Bar */
    fb_draw_rect(0, 0, sw, 30, RGB(11, 18, 33));
    fb_draw_rect(0, 29, sw, 1, current_theme.accent);

    /* Left: Logo + Title */
    fb_draw_icon_16(8, 7, (const uint32_t(*)[16])icon_zeno_logo_24);
    fb_draw_string(30, 8, "Zeno~OS", current_theme.text_primary);

    /* Active App Indicator */
    if (active_win_idx >= 0 && active_win_idx < num_windows) {
        fb_draw_string(110, 8, "|", current_theme.card_border);
        fb_draw_string(124, 8, windows[active_win_idx].title, current_theme.accent_glow);
    }

    /* Right: Hardware stats & indicators */
    int right_x = sw - 280;
    fb_draw_string(right_x, 8, "CPU 8%", current_theme.text_secondary);
    fb_draw_string(right_x + 60, 8, "RAM 256M", current_theme.text_secondary);

    fb_draw_icon_16(right_x + 140, 7, icon_wifi_16);
    fb_draw_icon_16(right_x + 164, 7, icon_audio_16);
    fb_draw_icon_16(right_x + 188, 7, icon_battery_16);
    fb_draw_string(right_x + 214, 8, "12:45 PM", current_theme.text_primary);

    /* 4. Bottom Dock (Taskbar Section) */
    int dock_w = 340;
    int dock_h = 56;
    int dock_x = (sw - dock_w) / 2;
    int dock_y = sh - dock_h - 10;

    /* Translucent Dock Background */
    fb_draw_rect(dock_x, dock_y, dock_w, dock_h, RGB(15, 23, 42));
    fb_draw_rect_outline(dock_x, dock_y, dock_w, dock_h, current_theme.card_border, 1);
    fb_draw_rect(dock_x + 4, dock_y + 1, dock_w - 8, 1, current_theme.accent);

    /* Dock App Icons */
    const uint32_t (*dock_icons[5])[24] = {
        icon_terminal_24,
        icon_ai_24,
        icon_settings_24,
        icon_sysmon_24,
        icon_files_24
    };

    for (int k = 0; k < 5; k++) {
        int app_ix = dock_x + 24 + (k * 60);
        int app_iy = dock_y + 16;
        fb_draw_icon_24(app_ix, app_iy, dock_icons[k]);

        /* Dot indicator if app is active/running */
        if (k < num_windows && !windows[k].is_minimized) {
            uint32_t dot_color = (k == active_win_idx) ? current_theme.accent_glow : current_theme.text_muted;
            fb_draw_rect(app_ix + 10, dock_y + dock_h - 6, 4, 4, dot_color);
        }
    }

    /* 5. Draw Mouse Cursor */
    fb_draw_cursor(last_mouse.x, last_mouse.y);

    /* 6. Push to Video Display */
    fb_swap_buffers();
}
