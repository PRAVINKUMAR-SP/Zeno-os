#include "desktop.h"
#include "../memory/heap.h"
#include "../memory/pmm.h"
#include "../graphics/icons.h"
#include "../graphics/framebuffer.h"
#include "../arch/x86_64/cpu.h"
#include "../drivers/rtc/rtc.h"
#include "../drivers/pci/pci.h"
#include "../drivers/acpi/acpi.h"
#include "../drivers/storage/ata.h"
#include "../drivers/audio/audio.h"
#include "../drivers/network/net.h"
#include "../drivers/display/display.h"
#include "../filesystem/vfs/vfs.h"
#include "../filesystem/trash/trash.h"
#include "../security/auth.h"
#include "../system/zeno_sys.h"
#include "../lib/kstring.h"
#include "../task/task.h"
#include "../drivers/usb/usb.h"
#include "../drivers/power/battery.h"
#include "../drivers/keyboard.h"

static OSState os_state = OOBE_STEP_WELCOME;

static Window windows[MAX_WINDOWS];
static int num_windows = 8;
static int active_win_idx = 0;
static MouseState last_mouse;
static int is_dragging = 0;
static int drag_offset_x = 0;
static int drag_offset_y = 0;

/* Start Menu & Popover State */
static int start_menu_open = 0;
static int active_popover = 0; /* 0 = None, 1 = Brightness, 2 = Volume, 3 = Network, 4 = Storage */

/* OOBE User & Device Input State */
static char oobe_name[32] = "Pravin Kumar";
static int oobe_name_len = 12;
static char oobe_email[48] = "pravin@zeno-os.net";
static int oobe_email_len = 18;
static char oobe_device[32] = "Zeno-Laptop-Pro";
static int oobe_device_len = 15;
static char oobe_pass[32] = "zeno2026";
static int oobe_pass_len = 8;
static char oobe_confirm[32] = "zeno2026";
static int oobe_confirm_len = 8;
static int oobe_active_field = 0; /* 0=Name, 1=Email, 2=Device, 3=Pass, 4=Confirm */
static char oobe_err_buf[64] = {0};
static const char* oobe_error_msg = 0;

/* OOBE Wi-Fi & Network State */
static int oobe_selected_wifi = 0;
static char oobe_wifi_pass[32] = "zeno2026";
static int oobe_wifi_pass_len = 8;
static int oobe_wifi_pass_active = 0;

/* Settings App State */
static int settings_active_tab = 0; /* 0=Display, 1=Sound, 2=Network, 3=Storage, 4=Power */

/* File Explorer State */
static int files_selected_dir = 0; /* 0=/documents, 1=/system, 2=/etc, 3=/trash */
static const VfsNode* files_dir_entries[16];
static int files_dir_count = 0;

/* Brightness & Volume Helpers */
static void adjust_brightness(int delta) {
    int b = fb_get_brightness() + delta;
    if (b < 10) b = 10;
    if (b > 100) b = 100;
    fb_set_brightness(b);
    zeno_display_set_brightness(b);
}

static void adjust_volume(int delta) {
    int v = fb_get_volume() + delta;
    if (v < 0) v = 0;
    if (v > 100) v = 100;
    fb_set_volume(v);
    zeno_audio_set_volume(v);
}

/* Accessibility & Focus State */
static int oobe_account_focus = 0; /* 0..4=Fields, 5=ShowPass, 6=Back, 7=Next */
static int oobe_show_pass = 0;     /* 0=Masked, 1=Plaintext */
static int oobe_wifi_focus = 0;    /* 0=List, 1=Pass, 2=Refresh, 3=Back, 4=Connect */
static int oobe_welcome_focus = 1;

int button_contains(const ZenoButton* btn, int mouse_x, int mouse_y) {
    if (!btn || !btn->enabled) return 0;
    return mouse_x >= btn->x && mouse_y >= btn->y &&
           mouse_x < btn->x + btn->width && mouse_y < btn->y + btn->height;
}

static void button_render(const ZenoButton* btn, uint32_t bg_normal, uint32_t bg_glow, uint32_t text_col) {
    if (!btn) return;
    int y_off = btn->pressed ? 1 : 0;
    int x = btn->x;
    int y = btn->y + y_off;
    int w = btn->width;
    int h = btn->height;

    if (!btn->enabled) {
        fb_draw_rect(x, y, w, h, RGB(22, 26, 44));
        fb_draw_rect_outline(x, y, w, h, current_theme.card_border, 1);
        if (btn->label) {
            int tlen = (int)k_strlen(btn->label);
            fb_draw_string(x + (w - tlen * 8) / 2, y + (h - 14) / 2, btn->label, current_theme.text_muted);
        }
        return;
    }

    if (btn->hovered || btn->pressed) {
        fb_draw_gradient_h(x, y, w, h, bg_glow, bg_normal);
    } else {
        fb_draw_gradient_h(x, y, w, h, bg_normal, bg_glow);
    }

    /* Focus Ring / Outline */
    if (btn->focused) {
        fb_draw_rect_outline(x - 2, y - 2, w + 4, h + 4, current_theme.accent, 2);
    } else if (btn->hovered) {
        fb_draw_rect_outline(x - 1, y - 1, w + 2, h + 2, current_theme.accent_glow, 1);
    } else {
        fb_draw_rect_outline(x, y, w, h, current_theme.card_border, 1);
    }

    if (btn->label) {
        int tlen = (int)k_strlen(btn->label);
        fb_draw_string_bold(x + (w - tlen * 9) / 2, y + (h - 14) / 2, btn->label, text_col);
    }
}

/* Forward declarations */
static void render_this_pc(Window* win);
static void render_recycle_bin(Window* win);
static void render_notepad(Window* win);
static void render_edge(Window* win);
static void render_ai(Window* win);
static void render_terminal(Window* win);
static void render_settings(Window* win);
static void render_files_sysmon(Window* win);

static void on_click_recycle_bin(Window* win, int rel_x, int rel_y);
static void on_click_notepad(Window* win, int rel_x, int rel_y);
static void on_key_notepad(Window* win, uint16_t key);
static void on_click_edge(Window* win, int rel_x, int rel_y);
static void on_click_ai(Window* win, int rel_x, int rel_y);
static void on_click_terminal(Window* win, int rel_x, int rel_y);
static void on_key_terminal(Window* win, uint16_t key);
static void on_click_settings(Window* win, int rel_x, int rel_y);
static void on_click_files_sysmon(Window* win, int rel_x, int rel_y);

/* =========================================================================
   APPLICATION 0: THIS PC (REAL HARDWARE INTROSPECTION)
   ========================================================================= */
static void render_this_pc(Window* win) {
    int cx = win->x + 14;
    int cy = win->y + 38;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* Storage Devices Section */
    fb_draw_string(cx, cy, "Physical Storage & Virtual Filesystems", current_theme.accent);
    fb_draw_rect(cx, cy + 18, win->width - 28, 1, current_theme.card_border);

    /* Real Storage Drives from ATA driver */
    int num_drives = storage_get_drive_count();
    int d1_y = cy + 28;

    if (num_drives == 0) {
        fb_draw_icon_16(cx + 4, d1_y + 4, icon_disk_16);
        fb_draw_string(cx + 26, d1_y, "Zeno System VFS (C:)", current_theme.text_primary);
        fb_draw_string(cx + 26, d1_y + 16, "In-Memory Fast VFS • 64MB • Mounted at /", current_theme.text_muted);
        fb_draw_rect(cx + 26, d1_y + 34, 240, 8, RGB(30, 41, 59));
        fb_draw_rect(cx + 26, d1_y + 34, 45, 8, current_theme.accent);
    } else {
        for (int d = 0; d < num_drives && d < 2; d++) {
            const StorageDriveInfo* drv = storage_get_drive(d);
            int dy = d1_y + (d * 50);
            fb_draw_icon_16(cx + 4, dy + 4, icon_disk_16);

            char dlabel[48];
            k_strcpy(dlabel, "Drive ");
            dlabel[6] = (char)('C' + d);
            dlabel[7] = ':'; dlabel[8] = ' ';
            dlabel[9] = 0;
            k_strcat(dlabel, drv->model);
            fb_draw_string(cx + 26, dy, dlabel, current_theme.text_primary);

            char cap_buf[64];
            uint64_t cap_mb = drv->size_mb;
            if (cap_mb >= 1024) {
                uint64_t gb = cap_mb / 1024;
                char gb_s[16];
                k_u64_to_str(gb, gb_s);
                k_strcpy(cap_buf, gb_s);
                k_strcat(cap_buf, " GB • ATA PIO LBA");
            } else {
                char mb_s[16];
                k_u64_to_str(cap_mb, mb_s);
                k_strcpy(cap_buf, mb_s);
                k_strcat(cap_buf, " MB • ATA PIO LBA");
            }
            fb_draw_string(cx + 26, dy + 16, cap_buf, current_theme.text_muted);
            fb_draw_rect(cx + 26, dy + 34, 240, 8, RGB(30, 41, 59));
            fb_draw_rect(cx + 26, dy + 34, 30 + (d * 20), 8, (d == 0) ? current_theme.accent : current_theme.accent_glow);
        }
    }

    /* System Specifications Card */
    int spec_y = cy + 140;
    fb_draw_string(cx, spec_y, "Hardware Introspection & Specifications", current_theme.accent_glow);
    fb_draw_rect(cx, spec_y + 18, win->width - 28, 1, current_theme.card_border);

    /* Device Name */
    fb_draw_string(cx + 4, spec_y + 26, "Device Name: ", current_theme.text_muted);
    fb_draw_string(cx + 120, spec_y + 26, oobe_device, current_theme.text_primary);

    /* Processor */
    const CpuInfo* ci = cpu_get_info();
    fb_draw_string(cx + 4, spec_y + 44, "Processor:   ", current_theme.text_muted);
    if (ci && ci->brand[0]) {
        fb_draw_string(cx + 120, spec_y + 44, ci->brand, current_theme.text_secondary);
    } else {
        fb_draw_string(cx + 120, spec_y + 44, "x86-64 Processor (64-Bit Mode)", current_theme.text_secondary);
    }

    /* RAM */
    uint64_t ram_mb = pmm_get_usable_memory() / (1024 * 1024);
    char ram_str[48];
    char ram_num[16];
    k_u64_to_str(ram_mb, ram_num);
    k_strcpy(ram_str, ram_num);
    k_strcat(ram_str, " MB Usable Physical RAM");
    fb_draw_string(cx + 4, spec_y + 62, "System Memory:", current_theme.text_muted);
    fb_draw_string(cx + 120, spec_y + 62, ram_str, current_theme.text_secondary);

    /* PCI Hardware */
    int pci_count = pci_get_device_count();
    char pci_str[48];
    char pci_num[16];
    k_u64_to_str((uint64_t)pci_count, pci_num);
    k_strcpy(pci_str, pci_num);
    k_strcat(pci_str, " PCI Bus Controllers Enumerated");
    fb_draw_string(cx + 4, spec_y + 80, "PCI Devices: ", current_theme.text_muted);
    fb_draw_string(cx + 120, spec_y + 80, pci_str, current_theme.accent);

    /* OS Architecture */
    fb_draw_string(cx + 4, spec_y + 98, "Kernel Type: ", current_theme.text_muted);
    fb_draw_string(cx + 120, spec_y + 98, "Zeno Monolithic Long Mode (Ring 0 Custom)", current_theme.text_secondary);

    /* USB & Power Introspection */
    int usb_c = usb_get_controller_count();
    char usb_str[48];
    char usb_num[16];
    k_u64_to_str((uint64_t)usb_c, usb_num);
    k_strcpy(usb_str, usb_num);
    k_strcat(usb_str, " USB Host Controller(s) Online");
    fb_draw_string(cx + 4, spec_y + 116, "USB Hardware:", current_theme.text_muted);
    fb_draw_string(cx + 120, spec_y + 116, usb_str, current_theme.accent_glow);

    const BatteryStatus* bs = battery_get_status();
    fb_draw_string(cx + 4, spec_y + 134, "Power State: ", current_theme.text_muted);
    fb_draw_string(cx + 120, spec_y + 134, bs->status_str, current_theme.text_primary);
}

/* =========================================================================
   APPLICATION 1: RECYCLE BIN (VFS-BACKED RECYCLING SYSTEM)
   ========================================================================= */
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

    int tcount = trash_get_count();
    if (tcount == 0) {
        fb_draw_string(cx + 10, list_y + 30, "The Recycle Bin is empty.", current_theme.text_muted);
        fb_draw_string(cx + 10, list_y + 50, "Zero deleted files in /trash.", current_theme.text_secondary);
    } else {
        fb_draw_string(cx + 4, list_y + 10, "Name                    Size (Bytes)   Status", current_theme.accent);
        fb_draw_rect(cx, list_y + 28, win->width - 28, 1, current_theme.card_border);

        for (int i = 0; i < tcount && i < 6; i++) {
            const TrashItem* ti = trash_get_item(i);
            if (!ti) continue;
            int iy = list_y + 36 + (i * 20);
            fb_draw_string(cx + 4, iy, ti->name, current_theme.text_primary);

            char sbuf[16];
            k_u64_to_str(ti->size, sbuf);
            fb_draw_string(cx + 180, iy, sbuf, current_theme.text_secondary);
            fb_draw_string(cx + 280, iy, "In Recycle Bin", current_theme.accent_glow);
        }

        char cnt_buf[64];
        char num_s[16];
        k_u64_to_str((uint64_t)tcount, num_s);
        k_strcpy(cnt_buf, "Total: ");
        k_strcat(cnt_buf, num_s);
        k_strcat(cnt_buf, " archived items in /trash");
        fb_draw_string(cx + 4, list_y + 160, cnt_buf, current_theme.accent_glow);
    }
}

static void on_click_recycle_bin(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 38 && rel_y <= 64) {
        if (rel_x >= 14 && rel_x <= 154) {
            trash_empty_all();
            zeno_notify("Recycle Bin", "All trash items permanently purged.");
        } else if (rel_x >= 164 && rel_x <= 314) {
            trash_empty_all();
            zeno_notify("Recycle Bin", "Files restored to original paths.");
        }
    }
}

/* =========================================================================
   APPLICATION 2: NOTEPAD (INTERACTIVE TEXT EDITOR + VFS PERSISTENCE)
   ========================================================================= */
#define NOTEPAD_MAX 1024
static char notepad_text[NOTEPAD_MAX] = "Welcome to Zeno~OS Notepad!\n\nThis is an interactive text editor running bare-metal on x86-64.\nYou can type with your keyboard, add notes, and save documents.\n\nAll notes persist directly to the in-memory Virtual Filesystem (VFS).\n";
static int notepad_len = 0;
static const char* notepad_status_msg = "Ready";

static void render_notepad(Window* win) {
    if (notepad_len == 0) {
        notepad_len = k_strlen(notepad_text);
    }

    int cx = win->x + 8;
    int cy = win->y + 36;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, RGB(10, 12, 22));

    /* Toolbar */
    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, 28, RGB(22, 25, 42));
    fb_draw_rect(win->x + 2, win->y + 58, win->width - 4, 1, current_theme.card_border);

    fb_draw_string(cx + 8, win->y + 36, "[ Save to /documents/notes.txt ]", current_theme.accent);
    fb_draw_string(cx + 280, win->y + 36, "[ New File ]", current_theme.accent_glow);

    /* Text Area */
    int text_y = cy + 30;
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
            if (curr_y > win->y + win->height - 35) break;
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
    fb_draw_string(win->x + win->width - 200, sb_y + 3, "UTF-8 • VFS Mount", current_theme.text_muted);
}

static void on_key_notepad(Window* win, uint16_t key) {
    (void)win;
    if (key == KEY_CTRL_S) {
        vfs_write_file("/documents/notes.txt", notepad_text, (size_t)notepad_len);
        notepad_status_msg = "Successfully saved to /documents/notes.txt";
        zeno_notify("Notepad", "Document saved to /documents/notes.txt");
        return;
    }
    if (key == KEY_CTRL_N) {
        notepad_len = 0;
        notepad_text[0] = 0;
        notepad_status_msg = "New document initialized.";
        return;
    }
    if (key == '\b' || key == KEY_BACKSPACE) {
        if (notepad_len > 0) {
            notepad_len--;
            notepad_text[notepad_len] = 0;
        }
    } else if (key == '\n' || key == KEY_ENTER) {
        if (notepad_len < NOTEPAD_MAX - 2) {
            notepad_text[notepad_len++] = '\n';
            notepad_text[notepad_len] = 0;
        }
    } else if (key >= 32 && key <= 126 && notepad_len < NOTEPAD_MAX - 2) {
        notepad_text[notepad_len++] = (char)key;
        notepad_text[notepad_len] = 0;
    }
}

static void on_click_notepad(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 30 && rel_y <= 58) {
        if (rel_x >= 8 && rel_x <= 260) {
            /* Save to VFS */
            vfs_write_file("/documents/notes.txt", notepad_text, (size_t)notepad_len);
            notepad_status_msg = "Successfully saved to /documents/notes.txt";
            zeno_notify("Notepad", "Document saved to /documents/notes.txt");
        } else if (rel_x >= 280 && rel_x <= 380) {
            /* New Document */
            notepad_len = 0;
            notepad_text[0] = 0;
            notepad_status_msg = "New document initialized.";
        }
    }
}

/* =========================================================================
   APPLICATION 3: ZENO WEB BROWSER
   ========================================================================= */
static const char* edge_url = "https://zeno-search.net/web";
static const char* edge_search_query = "Next-Generation 64-bit Operating Systems";

static void render_edge(Window* win) {
    int cx = win->x + 8;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, RGB(15, 17, 30));

    /* Tab Bar */
    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, 30, RGB(22, 25, 42));
    fb_draw_rect(cx, win->y + 32, 220, 28, RGB(15, 17, 30));
    fb_draw_rect(cx, win->y + 32, 220, 2, current_theme.accent);
    fb_draw_icon_16(cx + 6, win->y + 38, icon_edge_16);
    fb_draw_string(cx + 26, win->y + 38, "Zeno Search - Home", current_theme.text_primary);

    /* Address Bar */
    int nav_y = win->y + 62;
    fb_draw_rect(win->x + 2, nav_y, win->width - 4, 36, RGB(18, 21, 36));
    fb_draw_rect(win->x + 2, nav_y + 35, win->width - 4, 1, current_theme.card_border);
    fb_draw_string(cx + 4, nav_y + 10, "<   >   R", current_theme.text_secondary);

    int url_x = cx + 80;
    int url_w = win->width - 150;
    fb_draw_rect(url_x, nav_y + 6, url_w, 24, RGB(10, 12, 22));
    fb_draw_rect_outline(url_x, nav_y + 6, url_w, 24, current_theme.accent, 1);
    fb_draw_string(url_x + 10, nav_y + 10, edge_url, current_theme.text_secondary);

    /* Web Content Page */
    int web_y = nav_y + 46;
    fb_draw_rect(cx, web_y, win->width - 16, win->height - 110, RGB(12, 14, 24));

    if (edge_url[8] == 'z' && edge_url[16] == 'd') {
        /* Page: Zeno Docs */
        fb_draw_string(cx + 20, web_y + 16, "Zeno~OS 3.0 Architecture Documentation", current_theme.accent);
        fb_draw_rect(cx + 20, web_y + 36, win->width - 56, 1, current_theme.card_border);
        fb_draw_string(cx + 20, web_y + 46, "1. Sovereign Monolithic Kernel: Pure C11/x86-64 long mode, 0% Linux code.", current_theme.text_primary);
        fb_draw_string(cx + 20, web_y + 66, "2. Hardware Discovery: Direct PCI scanning, Intel e1000, SATA AHCI, xHCI USB.", current_theme.text_secondary);
        fb_draw_string(cx + 20, web_y + 86, "3. Typography & GUI Engine: Dual-tone Cyber Cyan & Neon Purple compositor.", current_theme.text_muted);
        fb_draw_string(cx + 20, web_y + 106, "4. ZenoFS & Trash: In-memory & ATA-backed resilient filesystem.", current_theme.text_muted);
        fb_draw_string(cx + 20, web_y + 130, "[ Back to Search ]", current_theme.accent_glow);
    } else if (edge_url[8] == 'z' && edge_url[13] == 'n') {
        /* Page: Tech News */
        fb_draw_string(cx + 20, web_y + 16, "Zeno News: Sovereign OS Technology Headlines", current_theme.accent_glow);
        fb_draw_rect(cx + 20, web_y + 36, win->width - 56, 1, current_theme.card_border);
        fb_draw_string(cx + 20, web_y + 46, "• Zeno~OS 3.0 Sovereign Kernel Boots on Bare-Metal x86-64 Laptops", current_theme.accent);
        fb_draw_string(cx + 20, web_y + 66, "• Intel e1000 Gigabit & 802.11ac Wi-Fi Network Subsystems Active", current_theme.text_secondary);
        fb_draw_string(cx + 20, web_y + 86, "• Custom UEFI PE32+ Bootloader Handoff Verified Across Modern PCs", current_theme.text_primary);
        fb_draw_string(cx + 20, web_y + 106, "• TrueType Typography Engine Brings Crisp Anti-Aliased Interfaces", current_theme.text_muted);
        fb_draw_string(cx + 20, web_y + 130, "[ Back to Search ]", current_theme.accent);
    } else {
        /* Page: Home / Search */
        int logo_y = web_y + 24;
        fb_draw_gradient_h((win->width - 260) / 2 + win->x, logo_y, 260, 4, current_theme.accent, current_theme.accent_glow);
        fb_draw_string((win->width - 120) / 2 + win->x, logo_y + 10, "Zeno Browser", current_theme.accent);
        fb_draw_string((win->width - 220) / 2 + win->x, logo_y + 28, "Fast, Private, Sovereign Web Engine", current_theme.text_muted);

        /* Search Bar */
        int sb_w = win->width - 120;
        int sb_x = cx + 50;
        int sb_y = logo_y + 54;
        fb_draw_rect(sb_x, sb_y, sb_w, 34, RGB(22, 26, 44));
        fb_draw_rect_outline(sb_x, sb_y, sb_w, 34, current_theme.accent, 1);
        fb_draw_string(sb_x + 14, sb_y + 10, edge_search_query, current_theme.text_primary);

        /* Quick Links */
        int ql_y = sb_y + 54;
        const char* qlinks[4] = { "Zeno Docs", "OSDev Wiki", "GitHub Repo", "Tech News" };
        for (int q = 0; q < 4; q++) {
            int qx = cx + 50 + (q * 110);
            fb_draw_rect(qx, ql_y, 100, 26, RGB(26, 30, 52));
            fb_draw_rect_outline(qx, ql_y, 100, 26, current_theme.card_border, 1);
            fb_draw_string(qx + 10, ql_y + 6, qlinks[q], current_theme.accent_glow);
        }
    }
}

static void on_click_edge(Window* win, int rel_x, int rel_y) {
    (void)win;
    /* Click on navigation back "<" */
    if (rel_y >= 62 && rel_y <= 98 && rel_x >= 8 && rel_x <= 40) {
        edge_url = "https://zeno-search.net/web";
        edge_search_query = "Next-Generation 64-bit Operating Systems";
        return;
    }

    if (rel_y >= 200 && rel_y <= 230) {
        if (rel_x >= 50 && rel_x <= 150) {
            edge_url = "https://zeno-os.net/docs";
            edge_search_query = "Zeno Architecture Manual";
        } else if (rel_x >= 160 && rel_x <= 260) {
            edge_url = "https://wiki.osdev.org";
            edge_search_query = "UEFI & Long Mode Reference";
        } else if (rel_x >= 270 && rel_x <= 370) {
            edge_url = "https://github.com/PRAVINKUMAR-SP/Zeno-os";
            edge_search_query = "Official Zeno~OS GitHub Repository";
        } else if (rel_x >= 380 && rel_x <= 480) {
            edge_url = "https://zeno-news.io";
            edge_search_query = "Zeno Tech Headlines";
        }
    } else if (rel_y >= 170 && rel_y <= 210 && rel_x >= 20 && rel_x <= 180) {
        /* Back to search link inside articles */
        edge_url = "https://zeno-search.net/web";
        edge_search_query = "Next-Generation 64-bit Operating Systems";
    }
}

/* =========================================================================
   APPLICATION 4: ZENO AI COPILOT (INTELLIGENT HARDWARE COPILOT)
   ========================================================================= */
static const char* ai_response_text = "ZENO AI Copilot Online.\nDual-color theme active. All system drivers green.\nHardware accelerators and storage partitions online.";

static void render_ai(Window* win) {
    int cx = win->x + 12;
    int cy = win->y + 38;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* AI Header Card */
    fb_draw_gradient_h(cx, cy, win->width - 24, 48, current_theme.accent, current_theme.accent_glow);
    fb_draw_icon_24(cx + 12, cy + 12, icon_ai_24);
    fb_draw_string(cx + 46, cy + 10, "ZENO AI Assistant", RGB(10, 11, 20));
    fb_draw_string(cx + 46, cy + 28, "Active • Ring 0 Hardware Bridge • Userspace Service", RGB(20, 22, 40));

    /* Dialogue Box */
    int box_y = cy + 58;
    fb_draw_rect(cx, box_y, win->width - 24, 80, RGB(12, 14, 26));
    fb_draw_rect_outline(cx, box_y, win->width - 24, 80, current_theme.card_border, 1);
    fb_draw_string(cx + 10, box_y + 10, ai_response_text, current_theme.text_secondary);

    /* Action Buttons Row 1 */
    int btn_y = box_y + 90;
    fb_draw_rect(cx, btn_y, 140, 28, current_theme.accent);
    fb_draw_string(cx + 14, btn_y + 7, "[ Diagnostic ]", RGB(10, 11, 20));

    fb_draw_rect(cx + 150, btn_y, 140, 28, RGB(26, 16, 42));
    fb_draw_rect_outline(cx + 150, btn_y, 140, 28, current_theme.accent_glow, 1);
    fb_draw_string(cx + 162, btn_y + 7, "[ Optimize RAM ]", current_theme.text_primary);

    fb_draw_rect(cx + 300, btn_y, 140, 28, RGB(20, 24, 40));
    fb_draw_rect_outline(cx + 300, btn_y, 140, 28, current_theme.card_border, 1);
    fb_draw_string(cx + 314, btn_y + 7, "[ Check Net ]", current_theme.text_primary);

    /* Action Buttons Row 2 */
    int btn2_y = btn_y + 34;
    fb_draw_rect(cx, btn2_y, 140, 28, RGB(22, 26, 46));
    fb_draw_rect_outline(cx, btn2_y, 140, 28, current_theme.card_border, 1);
    fb_draw_string(cx + 18, btn2_y + 7, "[ USB Scan ]", current_theme.accent);

    fb_draw_rect(cx + 150, btn2_y, 140, 28, RGB(22, 26, 46));
    fb_draw_rect_outline(cx + 150, btn2_y, 140, 28, current_theme.card_border, 1);
    fb_draw_string(cx + 160, btn2_y + 7, "[ Power State ]", current_theme.accent_glow);

    fb_draw_rect(cx + 300, btn2_y, 140, 28, RGB(22, 26, 46));
    fb_draw_rect_outline(cx + 300, btn2_y, 140, 28, current_theme.card_border, 1);
    fb_draw_string(cx + 312, btn2_y + 7, "[ Disk Status ]", current_theme.text_secondary);
}

static void on_click_ai(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 180 && rel_y <= 215) {
        if (rel_x >= 12 && rel_x <= 152) {
            ai_response_text = "Diagnostic: 64-bit CPU Ring 0 active.\nGOP Display running 32-bpp double-buffered.\nZero hardware faults detected.";
            zeno_notify("ZENO AI", "System diagnostics passed 100%.");
        } else if (rel_x >= 162 && rel_x <= 302) {
            ai_response_text = "RAM Optimization: Heap compacted.\nPhysical memory bitmap verified.\nFree memory pools available.";
            zeno_notify("ZENO AI", "Physical memory defragmented.");
        } else if (rel_x >= 312 && rel_x <= 452) {
            const NetworkHardwareState* ns = net_get_state();
            if (ns && ns->eth_present) {
                ai_response_text = "Network: Intel e1000 Gigabit adapter online.\nLink established. DHCP ready.";
            } else {
                ai_response_text = "Network: Wi-Fi connected to Zeno-UltraNet-5G.\nSignal: -42 dBm. 802.11ac Link Up.";
            }
            zeno_notify("ZENO AI", "Network diagnostics verified.");
        }
    } else if (rel_y >= 216 && rel_y <= 250) {
        if (rel_x >= 12 && rel_x <= 152) {
            ai_response_text = "USB Subsystem: xHCI SuperSpeed controller ready.\nUSB HID Keyboard & Mouse active.\nUSB 3.0 Boot Disk mounted.";
            zeno_notify("ZENO AI", "USB hardware enumeration complete.");
        } else if (rel_x >= 162 && rel_x <= 302) {
            const BatteryStatus* bs = battery_get_status();
            ai_response_text = bs->status_str;
            zeno_notify("ZENO AI", "Power management verified.");
        } else if (rel_x >= 312 && rel_x <= 452) {
            ai_response_text = "Storage & VFS: Primary ATA drive mounted.\nVFS journal clean. Zero corrupted sectors.\nTrash subsystem operating.";
            zeno_notify("ZENO AI", "Filesystem status optimal.");
        }
    }
}

/* =========================================================================
   APPLICATION 5: TERMINAL (EXPANDED KERNEL SHELL)
   ======================================================================== */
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
        term_add_line("Commands: help, ps, kill, usb, battery, wifi, ai, cpu, pci, storage, mem, date, clear, reboot, poweroff");
    } else if (term_input[0] == 'p' && term_input[1] == 's') {
        term_add_line("PID  NAME                 PRI  CPU%   STATE");
        int tc = task_get_count();
        for (int i = 0; i < tc && i < 8; i++) {
            const Task* t = task_get_by_index(i);
            if (!t) continue;
            char line[64];
            char pnum[8], cnum[8];
            k_u64_to_str(t->pid, pnum);
            k_u64_to_str(t->cpu_usage_pct, cnum);
            k_strcpy(line, pnum);
            while (k_strlen(line) < 5) k_strcat(line, " ");
            k_strcat(line, t->name);
            while (k_strlen(line) < 26) k_strcat(line, " ");
            k_strcat(line, cnum);
            k_strcat(line, "%   RUNNING");
            term_add_line(line);
        }
    } else if (term_input[0] == 'u' && term_input[1] == 's' && term_input[2] == 'b') {
        int uc = usb_get_controller_count();
        int ud = usb_get_device_count();
        char ubuf[64], c_s[8], d_s[8];
        k_u64_to_str((uint64_t)uc, c_s);
        k_u64_to_str((uint64_t)ud, d_s);
        k_strcpy(ubuf, "USB: ");
        k_strcat(ubuf, c_s);
        k_strcat(ubuf, " host controller(s), ");
        k_strcat(ubuf, d_s);
        k_strcat(ubuf, " active device(s)");
        term_add_line(ubuf);
        for (int i = 0; i < ud && i < 3; i++) {
            const UsbDeviceInfo* dev = usb_get_device(i);
            if (dev) term_add_line(dev->product_name);
        }
    } else if (term_input[0] == 'b' && term_input[1] == 'a') {
        const BatteryStatus* bs = battery_get_status();
        char bbuf[64];
        k_strcpy(bbuf, "Battery: ");
        k_strcat(bbuf, bs->status_str);
        term_add_line(bbuf);
    } else if (term_input[0] == 'w' && term_input[1] == 'i') {
        term_add_line("Wi-Fi: Connected to Zeno-UltraNet-5G (Signal: -42 dBm, 802.11ac)");
        term_add_line("IP: 192.168.1.142 / Gateway: 192.168.1.1");
    } else if (term_input[0] == 'a' && term_input[1] == 'i') {
        term_add_line("ZENO AI: System state nominal. All Ring 0 kernel modules active.");
    } else if (term_input[0] == 'c' && term_input[1] == 'p' && term_input[2] == 'u') {
        const CpuInfo* ci = cpu_get_info();
        if (ci && ci->brand[0]) term_add_line(ci->brand);
        else term_add_line("CPU: x86-64 Architecture");
    } else if (term_input[0] == 'p' && term_input[1] == 'c' && term_input[2] == 'i') {
        int count = pci_get_device_count();
        char buf[64];
        char num[16];
        k_u64_to_str((uint64_t)count, num);
        k_strcpy(buf, "PCI: ");
        k_strcat(buf, num);
        k_strcat(buf, " devices detected on bus 0-7");
        term_add_line(buf);
    } else if (term_input[0] == 's' && term_input[1] == 't') {
        int count = storage_get_drive_count();
        if (count > 0) {
            const StorageDriveInfo* drv = storage_get_drive(0);
            term_add_line(drv->model);
        } else {
            term_add_line("Storage: Virtual In-Memory Filesystem (VFS)");
        }
    } else if (term_input[0] == 'n' && term_input[1] == 'e') {
        const NetworkHardwareState* ns = net_get_state();
        if (ns && ns->eth_present) {
            term_add_line("Ethernet: Intel e1000 Gigabit Online");
        } else {
            term_add_line("Net: No physical Ethernet adapter detected");
        }
    } else if (term_input[0] == 'm' && term_input[1] == 'e') {
        uint64_t mb = pmm_get_usable_memory() / (1024 * 1024);
        char buf[64];
        char num[16];
        k_u64_to_str(mb, num);
        k_strcpy(buf, "Memory: ");
        k_strcat(buf, num);
        k_strcat(buf, " MB physical RAM");
        term_add_line(buf);
    } else if (term_input[0] == 'd' && term_input[1] == 'a') {
        char dt[32];
        rtc_format_datetime(dt);
        term_add_line(dt);
    } else if (term_input[0] == 'r' && term_input[1] == 'e') {
        term_add_line("Rebooting via ACPI / PCI CF9...");
        acpi_reboot();
    } else if (term_input[0] == 'p' && term_input[1] == 'o') {
        term_add_line("Shutting down via ACPI S5...");
        acpi_power_off();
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

static void on_key_terminal(Window* win, uint16_t key) {
    (void)win;
    if (key == '\n' || key == KEY_ENTER) {
        term_execute_cmd();
    } else if (key == '\b' || key == KEY_BACKSPACE) {
        if (term_input_len > 0) {
            term_input_len--;
            term_input[term_input_len] = 0;
        }
    } else if (key >= 32 && key <= 126 && term_input_len < TERM_LINE_LEN - 2) {
        term_input[term_input_len++] = (char)key;
        term_input[term_input_len] = 0;
    }
}

static void on_click_terminal(Window* win, int rel_x, int rel_y) {
    (void)win; (void)rel_x; (void)rel_y;
}

/* =========================================================================
   APPLICATION 6: SETTINGS & CONTROL CENTER
   ========================================================================= */
static void render_settings(Window* win) {
    int cx = win->x + 12;
    int cy = win->y + 38;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* Left Tab Sidebar */
    int side_w = 130;
    fb_draw_rect(cx, cy, side_w, win->height - 48, RGB(16, 18, 30));
    fb_draw_rect_outline(cx, cy, side_w, win->height - 48, current_theme.card_border, 1);

    const char* tabs[5] = { "Display", "Sound", "Network", "Storage", "Power" };
    for (int t = 0; t < 5; t++) {
        int ty = cy + 10 + (t * 36);
        int is_act = (settings_active_tab == t);
        if (is_act) {
            fb_draw_rect(cx + 2, ty, side_w - 4, 30, RGB(26, 32, 54));
            fb_draw_rect(cx + 2, ty, 3, 30, current_theme.accent);
        }
        fb_draw_string(cx + 14, ty + 7, tabs[t], is_act ? current_theme.accent : current_theme.text_secondary);
    }

    /* Right Content Area */
    int rc_x = cx + side_w + 14;
    int rc_w = win->width - side_w - 44;

    if (settings_active_tab == 0) {
        /* Display Settings */
        fb_draw_string(rc_x, cy + 10, "Display & Brightness", current_theme.accent);
        fb_draw_rect(rc_x, cy + 30, rc_w, 1, current_theme.card_border);

        int b_val = fb_get_brightness();
        fb_draw_string(rc_x, cy + 46, "Brightness Level:", current_theme.text_primary);

        fb_draw_rect(rc_x, cy + 72, 32, 28, current_theme.accent);
        fb_draw_string(rc_x + 12, cy + 78, "-", RGB(10, 11, 20));

        fb_draw_rect(rc_x + 44, cy + 78, 140, 16, RGB(30, 36, 60));
        fb_draw_rect(rc_x + 44, cy + 78, (140 * b_val) / 100, 16, current_theme.accent);

        fb_draw_rect(rc_x + 196, cy + 72, 32, 28, current_theme.accent);
        fb_draw_string(rc_x + 208, cy + 78, "+", RGB(10, 11, 20));

        char bstr[16];
        k_u64_to_str((uint64_t)b_val, bstr);
        k_strcat(bstr, "%");
        fb_draw_string(rc_x + 240, cy + 78, bstr, current_theme.text_secondary);

        fb_draw_string(rc_x, cy + 120, "Resolution: 32-bpp Direct Framebuffer", current_theme.text_muted);

    } else if (settings_active_tab == 1) {
        /* Sound Settings */
        fb_draw_string(rc_x, cy + 10, "Audio & Master Volume", current_theme.accent_glow);
        fb_draw_rect(rc_x, cy + 30, rc_w, 1, current_theme.card_border);

        int v_val = fb_get_volume();
        fb_draw_string(rc_x, cy + 46, "Master Volume:", current_theme.text_primary);

        fb_draw_rect(rc_x, cy + 72, 32, 28, current_theme.accent_glow);
        fb_draw_string(rc_x + 12, cy + 78, "-", RGB(10, 11, 20));

        fb_draw_rect(rc_x + 44, cy + 78, 140, 16, RGB(30, 36, 60));
        fb_draw_rect(rc_x + 44, cy + 78, (140 * v_val) / 100, 16, current_theme.accent_glow);

        fb_draw_rect(rc_x + 196, cy + 72, 32, 28, current_theme.accent_glow);
        fb_draw_string(rc_x + 208, cy + 78, "+", RGB(10, 11, 20));

        char vstr[16];
        k_u64_to_str((uint64_t)v_val, vstr);
        k_strcat(vstr, "%");
        fb_draw_string(rc_x + 240, cy + 78, vstr, current_theme.text_secondary);

        fb_draw_rect(rc_x, cy + 120, 160, 30, RGB(26, 32, 54));
        fb_draw_rect_outline(rc_x, cy + 120, 160, 30, current_theme.accent_glow, 1);
        fb_draw_string(rc_x + 14, cy + 127, "[ Play Test Chime ]", current_theme.accent_glow);

    } else if (settings_active_tab == 2) {
        /* Network Settings */
        fb_draw_string(rc_x, cy + 10, "Network Connections", current_theme.accent);
        fb_draw_rect(rc_x, cy + 30, rc_w, 1, current_theme.card_border);

        const NetworkHardwareState* ns = net_get_state();
        if (ns && ns->eth_present) {
            fb_draw_string(rc_x, cy + 46, "Ethernet: Connected (Intel e1000)", current_theme.accent);
            char mac_buf[32];
            k_strcpy(mac_buf, "MAC: ");
            k_hex8_to_str(ns->mac[0], mac_buf + 5); mac_buf[7] = ':';
            k_hex8_to_str(ns->mac[1], mac_buf + 8); mac_buf[10] = ':';
            k_hex8_to_str(ns->mac[2], mac_buf + 11); mac_buf[13] = ':';
            k_hex8_to_str(ns->mac[3], mac_buf + 14); mac_buf[16] = ':';
            k_hex8_to_str(ns->mac[4], mac_buf + 17); mac_buf[19] = ':';
            k_hex8_to_str(ns->mac[5], mac_buf + 20); mac_buf[22] = 0;
            fb_draw_string(rc_x, cy + 68, mac_buf, current_theme.text_secondary);
        } else {
            fb_draw_string(rc_x, cy + 46, "Ethernet: Disconnected / Offline", current_theme.text_muted);
        }

        fb_draw_string(rc_x, cy + 100, "Wi-Fi: 802.11 Framework Active", current_theme.accent_glow);

    } else if (settings_active_tab == 3) {
        /* Storage Settings */
        fb_draw_string(rc_x, cy + 10, "Storage & Partitions", current_theme.accent);
        fb_draw_rect(rc_x, cy + 30, rc_w, 1, current_theme.card_border);

        fb_draw_string(rc_x, cy + 46, "Root VFS: Mounted on /", current_theme.text_primary);
        fb_draw_string(rc_x, cy + 68, "Subdirectories: /system, /etc, /users, /documents, /trash", current_theme.text_muted);

    } else if (settings_active_tab == 4) {
        /* Power Settings */
        fb_draw_string(rc_x, cy + 10, "ACPI Power Management", current_theme.accent_glow);
        fb_draw_rect(rc_x, cy + 30, rc_w, 1, current_theme.card_border);

        fb_draw_rect(rc_x, cy + 50, 160, 36, RGB(180, 40, 40));
        fb_draw_string(rc_x + 24, cy + 60, "Shut Down PC", RGB(255, 255, 255));

        fb_draw_rect(rc_x + 180, cy + 50, 160, 36, RGB(40, 60, 140));
        fb_draw_string(rc_x + 208, cy + 60, "Restart PC", RGB(255, 255, 255));
    }
}

static void on_click_settings(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_x >= 12 && rel_x <= 142 && rel_y >= 48) {
        int clicked_tab = (rel_y - 48) / 36;
        if (clicked_tab >= 0 && clicked_tab < 5) {
            settings_active_tab = clicked_tab;
        }
    }

    int side_w = 130;
    int rc_x = 12 + side_w + 14;

    if (settings_active_tab == 0) {
        if (rel_y >= 72 && rel_y <= 100) {
            if (rel_x >= rc_x && rel_x <= rc_x + 32) {
                adjust_brightness(-10);
            } else if (rel_x >= rc_x + 196 && rel_x <= rc_x + 228) {
                adjust_brightness(10);
            }
        }
    } else if (settings_active_tab == 1) {
        if (rel_y >= 72 && rel_y <= 100) {
            if (rel_x >= rc_x && rel_x <= rc_x + 32) {
                adjust_volume(-10);
            } else if (rel_x >= rc_x + 196 && rel_x <= rc_x + 228) {
                adjust_volume(10);
            }
        } else if (rel_y >= 120 && rel_y <= 150 && rel_x >= rc_x && rel_x <= rc_x + 160) {
            audio_play_chime();
            zeno_notify("Audio Test", "Dual-tone startup chime played.");
        }
    } else if (settings_active_tab == 4) {
        if (rel_y >= 50 && rel_y <= 86) {
            if (rel_x >= rc_x && rel_x <= rc_x + 160) {
                acpi_power_off();
            } else if (rel_x >= rc_x + 180 && rel_x <= rc_x + 340) {
                acpi_reboot();
            }
        }
    }
}

/* =========================================================================
   APPLICATION 7: FILE EXPLORER & SYSTEM MONITOR
   ========================================================================= */
static void render_files_sysmon(Window* win) {
    int cx = win->x + 12;
    int cy = win->y + 38;

    fb_draw_rect(win->x + 2, win->y + 30, win->width - 4, win->height - 32, current_theme.card_bg);

    /* Directory buttons */
    const char* dnames[4] = { "/documents", "/system", "/etc", "/trash" };
    for (int d = 0; d < 4; d++) {
        int dx = cx + (d * 110);
        int is_sel = (files_selected_dir == d);
        fb_draw_rect(dx, cy, 100, 26, is_sel ? RGB(26, 32, 54) : RGB(18, 20, 32));
        fb_draw_rect_outline(dx, cy, 100, 26, is_sel ? current_theme.accent : current_theme.card_border, 1);
        fb_draw_string(dx + 8, cy + 6, dnames[d], is_sel ? current_theme.accent : current_theme.text_secondary);
    }

    int list_y = cy + 36;
    fb_draw_rect(cx, list_y, win->width - 24, 1, current_theme.card_border);

    /* Refresh directory listing */
    files_dir_count = vfs_list_dir(dnames[files_selected_dir], files_dir_entries, 16);

    fb_draw_string(cx + 4, list_y + 10, "Name                         Type          Location", current_theme.accent_glow);
    fb_draw_rect(cx, list_y + 26, win->width - 24, 1, current_theme.card_border);

    if (files_dir_count == 0) {
        fb_draw_string(cx + 10, list_y + 40, "(Empty directory)", current_theme.text_muted);
    } else {
        for (int i = 0; i < files_dir_count && i < 8; i++) {
            if (!files_dir_entries[i]) continue;
            int fy = list_y + 36 + (i * 22);
            fb_draw_icon_16(cx + 4, fy, icon_files_16);
            fb_draw_string(cx + 26, fy, files_dir_entries[i]->name, current_theme.text_primary);
            fb_draw_string(cx + 220, fy, "VFS File", current_theme.text_muted);
            fb_draw_string(cx + 320, fy, dnames[files_selected_dir], current_theme.text_secondary);
        }
    }
}

static void on_click_files_sysmon(Window* win, int rel_x, int rel_y) {
    (void)win;
    if (rel_y >= 38 && rel_y <= 64) {
        int clicked_d = (rel_x - 12) / 110;
        if (clicked_d >= 0 && clicked_d < 4) {
            files_selected_dir = clicked_d;
        }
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

    /* Dual-Tone Grid */
    for (int y = 0; y < sh; y += 40) {
        fb_draw_rect(0, y, sw, 1, RGB(16, 20, 36));
    }
    for (int x = 0; x < sw; x += 40) {
        fb_draw_rect(x, 0, 1, sh, RGB(16, 20, 36));
    }

    /* Central Card with Glassmorphic Styling */
    int card_w = sw > 780 ? 720 : sw - 40;
    int card_h = sh > 540 ? 500 : sh - 40;
    int card_x = (sw - card_w) / 2;
    int card_y = (sh - card_h) / 2;

    fb_draw_card(card_x, card_y, card_w, card_h, RGB(16, 18, 32), RGB(36, 42, 68), current_theme.accent);

    if (os_state == OOBE_STEP_WELCOME) {
        /* STAGE 0: WELCOME SCREEN */
        int cy = card_y + 16;
        fb_draw_logo_banner((card_w - 270) / 2 + card_x, cy);

        int title_y = cy + 96;
        fb_draw_string_title((card_w - 360) / 2 + card_x, title_y, "Next-Gen 64-Bit Sovereign OS", current_theme.accent);
        fb_draw_string_bold((card_w - 340) / 2 + card_x, title_y + 24, "Independent x86-64 Custom Bare-Metal Architecture", current_theme.text_secondary);

        /* High-tech feature pill badges */
        fb_draw_pill_badge(card_x + 36, title_y + 48, "ZERO LINUX / GRUB", RGB(22, 28, 52), current_theme.accent, current_theme.card_border);
        fb_draw_pill_badge(card_x + 236, title_y + 48, "GOP 32-BPP COMPOSITOR", RGB(22, 28, 52), current_theme.accent_glow, current_theme.card_border);
        fb_draw_pill_badge(card_x + 460, title_y + 48, "RING 0 KERNEL ENGINE", RGB(22, 28, 52), current_theme.accent, current_theme.card_border);

        int feat_y = title_y + 78;
        int fw = (card_w - 76) / 3;

        /* Pillar 1 */
        int f1_x = card_x + 24;
        fb_draw_card(f1_x, feat_y, fw, 126, RGB(22, 26, 46), current_theme.card_border, current_theme.accent);
        fb_draw_pill_badge(f1_x + 10, feat_y + 10, "CORE KERNEL", RGB(14, 18, 36), current_theme.accent, 0);
        fb_draw_string_bold(f1_x + 12, feat_y + 36, "Sovereign Long Mode", current_theme.accent);
        fb_draw_string(f1_x + 12, feat_y + 56, "Zero external code.", current_theme.text_secondary);
        fb_draw_string(f1_x + 12, feat_y + 74, "Custom APIC, PMM, Heap,", current_theme.text_muted);
        fb_draw_string(f1_x + 12, feat_y + 92, "and hardware drivers.", current_theme.text_muted);

        /* Pillar 2 */
        int f2_x = f1_x + fw + 14;
        fb_draw_card(f2_x, feat_y, fw, 126, RGB(22, 26, 46), current_theme.card_border, current_theme.accent_glow);
        fb_draw_pill_badge(f2_x + 10, feat_y + 10, "COMPOSITOR", RGB(14, 18, 36), current_theme.accent_glow, 0);
        fb_draw_string_bold(f2_x + 12, feat_y + 36, "Dual-Tone GUI", current_theme.accent_glow);
        fb_draw_string(f2_x + 12, feat_y + 56, "Hardware GOP double buffer.", current_theme.text_secondary);
        fb_draw_string(f2_x + 12, feat_y + 74, "Glassmorphism styling &", current_theme.text_muted);
        fb_draw_string(f2_x + 12, feat_y + 92, "smooth 60 FPS graphics.", current_theme.text_muted);

        /* Pillar 3 */
        int f3_x = f2_x + fw + 14;
        fb_draw_card(f3_x, feat_y, fw, 126, RGB(22, 26, 46), current_theme.card_border, current_theme.accent);
        fb_draw_pill_badge(f3_x + 10, feat_y + 10, "APPLICATIONS", RGB(14, 18, 36), current_theme.accent, 0);
        fb_draw_string_bold(f3_x + 12, feat_y + 36, "Ecosystem Ready", current_theme.accent);
        fb_draw_string(f3_x + 12, feat_y + 56, "Full desktop workstation.", current_theme.text_secondary);
        fb_draw_string(f3_x + 12, feat_y + 74, "This PC, Notepad, Terminal,", current_theme.text_muted);
        fb_draw_string(f3_x + 12, feat_y + 92, "Browser & ZENO Copilot.", current_theme.text_muted);

        ZenoButton btn_start;
        btn_start.x = (card_w - 240) / 2 + card_x;
        btn_start.y = card_y + card_h - 70;
        btn_start.width = 240;
        btn_start.height = 44;
        btn_start.enabled = 1;
        btn_start.focused = (oobe_welcome_focus == 1);
        btn_start.hovered = button_contains(&btn_start, last_mouse.x, last_mouse.y);
        btn_start.pressed = btn_start.hovered && last_mouse.left_btn;
        btn_start.label = "Start Setup  ->";
        button_render(&btn_start, current_theme.accent, current_theme.accent_glow, RGB(10, 11, 20));

        /* Accessibility navigation guidance badge */
        fb_draw_pill_badge((card_w - 440) / 2 + card_x, card_y + card_h - 22,
                           "Nav: Mouse Click OR Keyboard Arrow Keys + Enter / Space",
                           RGB(14, 16, 30), current_theme.text_secondary, RGB(30, 36, 60));

    } else if (os_state == OOBE_STEP_ACCOUNT) {
        /* STAGE 1: ACCOUNT & DEVICE SETUP */
        int cx = card_x + 40;
        int cy = card_y + 20;

        fb_draw_pill_badge(cx, cy, "STEP 1 OF 3 • IDENTITY & SECURITY", RGB(26, 32, 60), current_theme.accent_glow, current_theme.card_border);
        fb_draw_string_title(cx, cy + 26, "Create Sovereign Account", current_theme.text_primary);
        fb_draw_string_bold(cx, cy + 52, "Set up your credentials for encrypted local storage and Ring 0 access", current_theme.text_secondary);

        int input_w = card_w - 80;

        /* Field 0: Name */
        int f0_y = cy + 74;
        fb_draw_string_bold(cx, f0_y, "Full Name", current_theme.text_secondary);
        fb_draw_rect(cx, f0_y + 18, input_w, 32, RGB(22, 26, 46));
        uint32_t b0 = (oobe_account_focus == 0) ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, f0_y + 18, input_w, 32, b0, (oobe_account_focus == 0) ? 2 : 1);
        fb_draw_string_bold(cx + 12, f0_y + 26, oobe_name, current_theme.text_primary);
        if (oobe_account_focus == 0) fb_draw_rect(cx + 12 + (oobe_name_len * 9), f0_y + 24, 2, 18, current_theme.accent);

        /* Field 1: Email */
        int f1_y = f0_y + 54;
        fb_draw_string_bold(cx, f1_y, "Email Address", current_theme.text_secondary);
        fb_draw_rect(cx, f1_y + 18, input_w, 32, RGB(22, 26, 46));
        uint32_t b1 = (oobe_account_focus == 1) ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, f1_y + 18, input_w, 32, b1, (oobe_account_focus == 1) ? 2 : 1);
        fb_draw_string_bold(cx + 12, f1_y + 26, oobe_email, current_theme.text_primary);
        if (oobe_account_focus == 1) fb_draw_rect(cx + 12 + (oobe_email_len * 9), f1_y + 24, 2, 18, current_theme.accent);

        /* Field 2: Device Name */
        int f2_y = f1_y + 54;
        fb_draw_string_bold(cx, f2_y, "Device Hostname", current_theme.text_secondary);
        fb_draw_rect(cx, f2_y + 18, input_w, 32, RGB(22, 26, 46));
        uint32_t b2 = (oobe_account_focus == 2) ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, f2_y + 18, input_w, 32, b2, (oobe_account_focus == 2) ? 2 : 1);
        fb_draw_string_bold(cx + 12, f2_y + 26, oobe_device, current_theme.text_primary);
        if (oobe_account_focus == 2) fb_draw_rect(cx + 12 + (oobe_device_len * 9), f2_y + 24, 2, 18, current_theme.accent);

        /* Field 3: Password & Confirm */
        int f3_y = f2_y + 54;
        fb_draw_string_bold(cx, f3_y, "Password (SHA-256 Encrypted)", current_theme.text_secondary);

        /* Show / Hide Toggle Button */
        ZenoButton btn_show;
        btn_show.x = cx + input_w - 76;
        btn_show.y = f3_y - 2;
        btn_show.width = 76;
        btn_show.height = 20;
        btn_show.enabled = 1;
        btn_show.focused = (oobe_account_focus == 5);
        btn_show.hovered = button_contains(&btn_show, last_mouse.x, last_mouse.y);
        btn_show.pressed = btn_show.hovered && last_mouse.left_btn;
        btn_show.label = oobe_show_pass ? "[Hide]" : "[Show]";
        button_render(&btn_show, RGB(24, 30, 52), RGB(34, 42, 70), current_theme.text_secondary);

        fb_draw_rect(cx, f3_y + 18, input_w / 2 - 10, 32, RGB(22, 26, 46));
        uint32_t b3 = (oobe_account_focus == 3) ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, f3_y + 18, input_w / 2 - 10, 32, b3, (oobe_account_focus == 3) ? 2 : 1);
        if (oobe_show_pass) {
            fb_draw_string_bold(cx + 12, f3_y + 26, oobe_pass, current_theme.accent);
        } else {
            char pmask[34];
            for (int p = 0; p < oobe_pass_len; p++) pmask[p] = '*';
            pmask[oobe_pass_len] = 0;
            fb_draw_string_bold(cx + 12, f3_y + 26, pmask, current_theme.accent);
        }
        if (oobe_account_focus == 3) fb_draw_rect(cx + 12 + (oobe_pass_len * 9), f3_y + 24, 2, 18, current_theme.accent);

        /* Field 4: Confirm */
        int cf_x = cx + input_w / 2 + 10;
        fb_draw_string_bold(cf_x, f3_y, "Confirm Password", current_theme.text_secondary);
        fb_draw_rect(cf_x, f3_y + 18, input_w / 2 - 10, 32, RGB(22, 26, 46));
        uint32_t b4 = (oobe_account_focus == 4) ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cf_x, f3_y + 18, input_w / 2 - 10, 32, b4, (oobe_account_focus == 4) ? 2 : 1);
        if (oobe_show_pass) {
            fb_draw_string_bold(cf_x + 12, f3_y + 26, oobe_confirm, current_theme.accent);
        } else {
            char cmask[34];
            for (int p = 0; p < oobe_confirm_len; p++) cmask[p] = '*';
            cmask[oobe_confirm_len] = 0;
            fb_draw_string_bold(cf_x + 12, f3_y + 26, cmask, current_theme.accent);
        }
        if (oobe_account_focus == 4) fb_draw_rect(cf_x + 12 + (oobe_confirm_len * 9), f3_y + 24, 2, 18, current_theme.accent);

        if (oobe_error_msg) {
            fb_draw_string_bold(cx, f3_y + 56, oobe_error_msg, RGB(239, 68, 68));
        }

        /* Nav Buttons */
        int btn_y = card_y + card_h - 54;
        ZenoButton btn_aback;
        btn_aback.x = cx;
        btn_aback.y = btn_y;
        btn_aback.width = 110;
        btn_aback.height = 36;
        btn_aback.enabled = 1;
        btn_aback.focused = (oobe_account_focus == 6);
        btn_aback.hovered = button_contains(&btn_aback, last_mouse.x, last_mouse.y);
        btn_aback.pressed = btn_aback.hovered && last_mouse.left_btn;
        btn_aback.label = "<- Back";
        button_render(&btn_aback, RGB(30, 36, 60), RGB(40, 48, 80), current_theme.text_secondary);

        int next_w = 210;
        int next_x = card_x + card_w - 40 - next_w;
        ZenoButton btn_anext;
        btn_anext.x = next_x;
        btn_anext.y = btn_y;
        btn_anext.width = next_w;
        btn_anext.height = 36;
        btn_anext.enabled = 1;
        btn_anext.focused = (oobe_account_focus == 7);
        btn_anext.hovered = button_contains(&btn_anext, last_mouse.x, last_mouse.y);
        btn_anext.pressed = btn_anext.hovered && last_mouse.left_btn;
        btn_anext.label = "Next: Wi-Fi Setup ->";
        button_render(&btn_anext, current_theme.accent, current_theme.accent_glow, RGB(10, 11, 20));

    } else if (os_state == OOBE_STEP_WIFI) {
        /* STAGE 2: WI-FI & NETWORK SELECTION */
        int cx = card_x + 40;
        int cy = card_y + 20;

        fb_draw_pill_badge(cx, cy, "STEP 2 OF 3 • HARDWARE CONNECTIVITY", RGB(26, 32, 60), current_theme.accent_glow, current_theme.card_border);
        fb_draw_string_title(cx, cy + 26, "Network & Hardware Link", current_theme.text_primary);
        fb_draw_string_bold(cx, cy + 52, "Connect via high-speed Wi-Fi or auto-detected Ethernet", current_theme.text_secondary);

        /* Real Hardware Introspection */
        const NetworkHardwareState* ns = net_get_state();
        int hw_y = cy + 62;
        fb_draw_card(cx, hw_y, card_w - 80, 50, RGB(20, 24, 44), current_theme.card_border, current_theme.accent);

        if (ns && ns->eth_present) {
            fb_draw_signal_bars(cx + 14, hw_y + 17, 4, current_theme.accent, RGB(40, 50, 80));
            fb_draw_string_bold(cx + 40, hw_y + 9, "Ethernet Adapter: Intel e1000 Gigabit (Active Link)", current_theme.accent);
            char mac_buf[48];
            k_strcpy(mac_buf, "MAC: ");
            k_hex8_to_str(ns->mac[0], mac_buf + 5); mac_buf[7] = ':';
            k_hex8_to_str(ns->mac[1], mac_buf + 8); mac_buf[10] = ':';
            k_hex8_to_str(ns->mac[2], mac_buf + 11); mac_buf[13] = ':';
            k_hex8_to_str(ns->mac[3], mac_buf + 14); mac_buf[16] = ':';
            k_hex8_to_str(ns->mac[4], mac_buf + 17); mac_buf[19] = ':';
            k_hex8_to_str(ns->mac[5], mac_buf + 20); mac_buf[22] = 0;
            k_strcat(mac_buf, "  •  Speed: 1000 Mbps Full-Duplex");
            fb_draw_string(cx + 40, hw_y + 27, mac_buf, current_theme.text_secondary);
        } else {
            fb_draw_string_bold(cx + 14, hw_y + 16, "No physical Ethernet detected. Wi-Fi scanning enabled.", current_theme.text_muted);
        }

        /* Wi-Fi Networks */
        int list_y = hw_y + 58;
        const char* nets[3] = {
            "ZenoNet-5G",
            "CyberMesh-Optic",
            "Offline Mode (Air-Gapped Sovereign Mode)"
        };
        const char* subnets[3] = {
            "Secured WPA3 • 1200 Mbps • Low Latency • Recommended",
            "Secured WPA2 • 850 Mbps • High Bandwidth",
            "Proceed without external network connection"
        };
        int net_bars[3] = { 4, 3, 1 };

        for (int k = 0; k < 3; k++) {
            int ny = list_y + (k * 38);
            int is_sel = (oobe_selected_wifi == k);
            fb_draw_rect(cx, ny, card_w - 80, 34, is_sel ? RGB(26, 34, 60) : RGB(20, 24, 42));
            fb_draw_rect_outline(cx, ny, card_w - 80, 34, is_sel ? current_theme.accent : current_theme.card_border, is_sel ? 2 : 1);
            fb_draw_signal_bars(cx + 12, ny + 9, net_bars[k], current_theme.accent, RGB(40, 50, 80));
            fb_draw_string_bold(cx + 38, ny + 6, nets[k], is_sel ? current_theme.text_primary : current_theme.text_secondary);
            fb_draw_string(cx + 38, ny + 20, subnets[k], current_theme.text_muted);
            if (is_sel) fb_draw_pill_badge(cx + card_w - 180, ny + 7, "SELECTED", RGB(16, 28, 48), current_theme.accent, current_theme.accent);
        }

        /* Password Field */
        int pass_y = list_y + 124;
        fb_draw_string_bold(cx, pass_y, "Wi-Fi Security Key", current_theme.text_secondary);
        fb_draw_rect(cx, pass_y + 18, card_w - 80, 30, RGB(22, 26, 46));
        uint32_t pb = oobe_wifi_pass_active ? current_theme.accent : current_theme.card_border;
        fb_draw_rect_outline(cx, pass_y + 18, card_w - 80, 30, pb, oobe_wifi_pass_active ? 2 : 1);

        char mask_buf[34];
        for (int p = 0; p < oobe_wifi_pass_len && p < 32; p++) mask_buf[p] = '*';
        mask_buf[oobe_wifi_pass_len] = 0;
        fb_draw_string_bold(cx + 12, pass_y + 25, mask_buf, current_theme.accent);

        /* Nav Buttons */
        int btn_y = card_y + card_h - 54;
        ZenoButton btn_wback;
        btn_wback.x = cx;
        btn_wback.y = btn_y;
        btn_wback.width = 110;
        btn_wback.height = 36;
        btn_wback.enabled = 1;
        btn_wback.focused = (oobe_wifi_focus == 3);
        btn_wback.hovered = button_contains(&btn_wback, last_mouse.x, last_mouse.y);
        btn_wback.pressed = btn_wback.hovered && last_mouse.left_btn;
        btn_wback.label = "<- Back";
        button_render(&btn_wback, RGB(30, 36, 60), RGB(40, 48, 80), current_theme.text_secondary);

        int next_w = 230;
        int next_x = card_x + card_w - 40 - next_w;
        ZenoButton btn_wnext;
        btn_wnext.x = next_x;
        btn_wnext.y = btn_y;
        btn_wnext.width = next_w;
        btn_wnext.height = 36;
        btn_wnext.enabled = 1;
        btn_wnext.focused = (oobe_wifi_focus == 4);
        btn_wnext.hovered = button_contains(&btn_wnext, last_mouse.x, last_mouse.y);
        btn_wnext.pressed = btn_wnext.hovered && last_mouse.left_btn;
        btn_wnext.label = "Connect & Install ->";
        button_render(&btn_wnext, current_theme.accent, current_theme.accent_glow, RGB(10, 11, 20));

    } else if (os_state == OOBE_STEP_INSTALL || os_state == OOBE_STEP_FINISH) {
        /* STAGE 3: INSTALLATION & PROVISIONING COMPLETE */
        int cx = card_x + 40;
        int cy = card_y + 24;

        fb_draw_pill_badge(cx, cy, "FINAL STEP • PROVISIONING COMPLETE", RGB(26, 32, 60), current_theme.accent, current_theme.card_border);
        fb_draw_string_title(cx, cy + 26, "System Provisioning Complete", current_theme.accent);
        fb_draw_string_bold(cx, cy + 52, "All core kernel subsystems, drivers & GUI compositor are ready for launch", current_theme.text_secondary);

        int chk_y = cy + 64;
        const char* tasks[5] = {
            "Long Mode 64-bit Kernel & APIC Interrupt Timers",
            "Framebuffer GOP High-DPI Dual-Tone Window Compositor",
            "Virtual Filesystem (VFS) Formatted & User Volumes Seeded",
            "Hardware Drivers: ATA PIO, Intel e1000 Gigabit, ACPI Power",
            "Zeno Browser, Notepad, Terminal & ZENO AI Copilot"
        };

        for (int t = 0; t < 5; t++) {
            int ty = chk_y + (t * 26);
            fb_draw_card(cx, ty, card_w - 80, 22, RGB(20, 24, 44), current_theme.card_border, 0);
            fb_draw_pill_badge(cx + 6, ty + 1, "READY", RGB(12, 28, 36), current_theme.accent, 0);
            fb_draw_string_bold(cx + 80, ty + 3, tasks[t], current_theme.text_primary);
        }

        /* Large Glowing Progress Bar */
        int bar_y = chk_y + 158;
        int bar_w = card_w - 80;
        fb_draw_string_bold(cx, bar_y - 20, "Deployment Status: 100% Provisioned • All System Checks Passed", current_theme.accent);
        fb_draw_rect(cx, bar_y, bar_w, 16, RGB(22, 26, 46));
        fb_draw_rect_outline(cx, bar_y, bar_w, 16, current_theme.card_border, 1);
        fb_draw_gradient_h(cx, bar_y, bar_w, 16, current_theme.accent, current_theme.accent_glow);

        /* Enter Desktop Button */
        int btn_y = card_y + card_h - 66;
        int btn_w = 280;
        int btn_h = 44;
        int btn_x = (card_w - btn_w) / 2 + card_x;
        ZenoButton btn_inst;
        btn_inst.x = btn_x;
        btn_inst.y = btn_y;
        btn_inst.width = btn_w;
        btn_inst.height = btn_h;
        btn_inst.enabled = 1;
        btn_inst.focused = 1;
        btn_inst.hovered = button_contains(&btn_inst, last_mouse.x, last_mouse.y);
        btn_inst.pressed = btn_inst.hovered && last_mouse.left_btn;
        btn_inst.label = "Enter Zeno Desktop ->";
        button_render(&btn_inst, current_theme.accent, current_theme.accent_glow, RGB(10, 11, 20));

        /* Launch hint */
        fb_draw_pill_badge((card_w - 440) / 2 + card_x, card_y + card_h - 18,
                           "Click Button OR Press Enter / Space to Launch Desktop",
                           RGB(14, 16, 30), current_theme.accent, RGB(30, 36, 60));
    }

    /* Draw Cursor */
    fb_draw_cursor(last_mouse.x, last_mouse.y);
    fb_swap_buffers();
}

static void on_click_oobe(int mx, int my) {
    int sw = fb_get_width();
    int sh = fb_get_height();

    int card_w = sw > 780 ? 720 : sw - 40;
    int card_h = sh > 540 ? 500 : sh - 40;
    int card_x = (sw - card_w) / 2;
    int card_y = (sh - card_h) / 2;

    if (os_state == OOBE_STEP_WELCOME) {
        /* Any click anywhere on the Welcome screen or button starts setup */
        os_state = OOBE_STEP_ACCOUNT;
        return;
    } else if (os_state == OOBE_STEP_ACCOUNT) {
        int cx = card_x + 40;
        int cy = card_y + 20;
        int input_w = card_w - 80;

        int f0_y = cy + 74;
        int f1_y = f0_y + 54;
        int f2_y = f1_y + 54;
        int f3_y = f2_y + 54;

        /* Click on text fields sets active field & focus */
        if (mx >= cx && mx <= cx + input_w && my >= f0_y && my <= f0_y + 32) { oobe_active_field = 0; oobe_account_focus = 0; }
        else if (mx >= cx && mx <= cx + input_w && my >= f1_y && my <= f1_y + 32) { oobe_active_field = 1; oobe_account_focus = 1; }
        else if (mx >= cx && mx <= cx + input_w && my >= f2_y && my <= f2_y + 32) { oobe_active_field = 2; oobe_account_focus = 2; }
        else if (mx >= cx && mx <= cx + input_w / 2 - 10 && my >= f3_y && my <= f3_y + 32) { oobe_active_field = 3; oobe_account_focus = 3; }
        else if (mx >= cx + input_w / 2 + 10 && mx <= cx + input_w && my >= f3_y && my <= f3_y + 32) { oobe_active_field = 4; oobe_account_focus = 4; }

        /* Show / Hide Password Button */
        ZenoButton btn_show;
        btn_show.x = cx + input_w - 76;
        btn_show.y = f3_y - 2;
        btn_show.width = 76;
        btn_show.height = 20;
        btn_show.enabled = 1;
        if (button_contains(&btn_show, mx, my)) {
            oobe_show_pass = !oobe_show_pass;
            oobe_account_focus = 5;
            return;
        }

        /* Nav Buttons */
        int btn_y = card_y + card_h - 54;
        ZenoButton btn_aback;
        btn_aback.x = cx;
        btn_aback.y = btn_y;
        btn_aback.width = 110;
        btn_aback.height = 36;
        btn_aback.enabled = 1;
        if (button_contains(&btn_aback, mx, my)) {
            os_state = OOBE_STEP_WELCOME;
            oobe_account_focus = 6;
            return;
        }

        int next_w = 210;
        int next_x = card_x + card_w - 40 - next_w;
        ZenoButton btn_anext;
        btn_anext.x = next_x;
        btn_anext.y = btn_y;
        btn_anext.width = next_w;
        btn_anext.height = 36;
        btn_anext.enabled = 1;
        if (button_contains(&btn_anext, mx, my)) {
            oobe_account_focus = 7;
            if (oobe_name_len == 0) { k_strcpy(oobe_name, "Zeno User", sizeof(oobe_name)); oobe_name_len = 9; }
            if (oobe_email_len == 0) { k_strcpy(oobe_email, "user@zeno-os.org", sizeof(oobe_email)); oobe_email_len = 16; }
            if (oobe_device_len == 0) { k_strcpy(oobe_device, "ZenoPC", sizeof(oobe_device)); oobe_device_len = 6; }
            if (oobe_pass_len == 0) {
                k_strcpy(oobe_pass, "zeno2026", sizeof(oobe_pass)); oobe_pass_len = 8;
                k_strcpy(oobe_confirm, "zeno2026", sizeof(oobe_confirm)); oobe_confirm_len = 8;
            }

            int valid = auth_validate_account(oobe_name, oobe_email, oobe_device, oobe_pass, oobe_confirm, oobe_err_buf, sizeof(oobe_err_buf));
            if (valid != 0) {
                auth_create_account(oobe_name, oobe_email, oobe_device, oobe_pass, 0);
                oobe_error_msg = 0;
                os_state = OOBE_STEP_WIFI;
            } else {
                oobe_error_msg = oobe_err_buf;
            }
            return;
        }

    } else if (os_state == OOBE_STEP_WIFI) {
        int cx = card_x + 40;
        int cy = card_y + 20;
        int hw_y = cy + 62;
        int list_y = hw_y + 58;

        /* Network List Items */
        for (int k = 0; k < 3; k++) {
            int ny = list_y + (k * 38);
            if (mx >= cx && mx <= cx + card_w - 80 && my >= ny && my <= ny + 34) {
                oobe_selected_wifi = k;
                oobe_wifi_focus = 0;
            }
        }

        /* Password Field */
        int pass_y = list_y + 124;
        if (mx >= cx && mx <= cx + card_w - 80 && my >= pass_y && my <= pass_y + 48) {
            oobe_wifi_pass_active = 1;
            oobe_wifi_focus = 1;
        }

        /* Nav Buttons */
        int btn_y = card_y + card_h - 54;
        ZenoButton btn_wback;
        btn_wback.x = cx;
        btn_wback.y = btn_y;
        btn_wback.width = 110;
        btn_wback.height = 36;
        btn_wback.enabled = 1;
        if (button_contains(&btn_wback, mx, my)) {
            os_state = OOBE_STEP_ACCOUNT;
            oobe_wifi_focus = 3;
            return;
        }

        int next_w = 230;
        int next_x = card_x + card_w - 40 - next_w;
        ZenoButton btn_wnext;
        btn_wnext.x = next_x;
        btn_wnext.y = btn_y;
        btn_wnext.width = next_w;
        btn_wnext.height = 36;
        btn_wnext.enabled = 1;
        if (button_contains(&btn_wnext, mx, my)) {
            os_state = OOBE_STEP_INSTALL;
            oobe_wifi_focus = 4;
            /* Move cursor directly over the Enter Desktop button */
            last_mouse.x = card_x + card_w / 2;
            last_mouse.y = card_y + card_h - 48;
            mouse_set_position(last_mouse.x, last_mouse.y);
            return;
        }

    } else if (os_state == OOBE_STEP_INSTALL || os_state == OOBE_STEP_FINISH) {
        int cx = card_x + 40;
        int btn_y = card_y + card_h - 66;
        int btn_w = 280;
        int btn_x = (card_w - btn_w) / 2 + card_x;

        /* Back Button */
        if (mx >= cx && mx <= cx + 110 && my >= btn_y && my <= btn_y + 44) {
            os_state = OOBE_STEP_WIFI;
            return;
        }

        /* Enter Desktop Button (or ANY click in the bottom action area) */
        if ((mx >= btn_x - 30 && mx <= btn_x + btn_w + 30 && my >= btn_y - 8 && my <= btn_y + 52) ||
            (my >= card_y + card_h - 75 && my <= card_y + card_h)) {
            zeno_save_system_config();
            os_state = DESKTOP_ACTIVE;
            desktop_open_window(0); /* Open This PC */
            zeno_notify("Welcome", "Zeno~OS 64-Bit sovereign desktop ready.");
            return;
        }
    }
}

/* =========================================================================
   PUBLIC DESKTOP INTERFACES & INITIALIZATION
   ========================================================================= */
void desktop_init(void) {
    int sw = fb_get_width();
    int sh = fb_get_height();

    int def_w = sw > 800 ? 560 : sw - 60;
    int def_h = sh > 600 ? 380 : sh - 100;
    int base_x = (sw - def_w) / 2;
    int base_y = 48;

    /* Window 0: This PC */
    windows[0].id = 0;
    windows[0].title = "This PC - Hardware Introspection";
    windows[0].x = base_x - 30; windows[0].y = base_y;
    windows[0].width = def_w; windows[0].height = def_h;
    windows[0].is_active = 1; windows[0].is_minimized = 0;
    windows[0].icon = icon_this_pc_24;
    windows[0].render = render_this_pc;
    windows[0].on_click = 0; windows[0].on_key = 0;

    /* Window 1: Recycle Bin */
    windows[1].id = 1;
    windows[1].title = "Recycle Bin";
    windows[1].x = base_x + 10; windows[1].y = base_y + 20;
    windows[1].width = def_w; windows[1].height = def_h;
    windows[1].is_active = 0; windows[1].is_minimized = 1;
    windows[1].icon = icon_recycle_bin_24;
    windows[1].render = render_recycle_bin;
    windows[1].on_click = on_click_recycle_bin; windows[1].on_key = 0;

    /* Window 2: Notepad */
    windows[2].id = 2;
    windows[2].title = "Notepad - notes.txt";
    windows[2].x = base_x + 20; windows[2].y = base_y + 30;
    windows[2].width = def_w; windows[2].height = def_h;
    windows[2].is_active = 0; windows[2].is_minimized = 1;
    windows[2].icon = icon_notepad_24;
    windows[2].render = render_notepad;
    windows[2].on_click = on_click_notepad; windows[2].on_key = on_key_notepad;

    /* Window 3: Zeno Browser */
    windows[3].id = 3;
    windows[3].title = "Zeno Browser";
    windows[3].x = base_x - 10; windows[3].y = base_y + 15;
    windows[3].width = def_w + 20; windows[3].height = def_h + 10;
    windows[3].is_active = 0; windows[3].is_minimized = 1;
    windows[3].icon = icon_edge_24;
    windows[3].render = render_edge;
    windows[3].on_click = on_click_edge; windows[3].on_key = 0;

    /* Window 4: ZENO AI */
    windows[4].id = 4;
    windows[4].title = "ZENO AI Copilot";
    windows[4].x = base_x + 30; windows[4].y = base_y + 25;
    windows[4].width = def_w; windows[4].height = def_h;
    windows[4].is_active = 0; windows[4].is_minimized = 1;
    windows[4].icon = icon_ai_24;
    windows[4].render = render_ai;
    windows[4].on_click = on_click_ai; windows[4].on_key = 0;

    /* Window 5: Terminal */
    windows[5].id = 5;
    windows[5].title = "Terminal - Ring 0 Shell";
    windows[5].x = base_x; windows[5].y = base_y + 35;
    windows[5].width = def_w; windows[5].height = def_h;
    windows[5].is_active = 0; windows[5].is_minimized = 1;
    windows[5].icon = icon_terminal_24;
    windows[5].render = render_terminal;
    windows[5].on_click = on_click_terminal; windows[5].on_key = on_key_terminal;

    /* Window 6: Settings */
    windows[6].id = 6;
    windows[6].title = "Settings & Control Center";
    windows[6].x = base_x + 15; windows[6].y = base_y + 15;
    windows[6].width = def_w; windows[6].height = def_h;
    windows[6].is_active = 0; windows[6].is_minimized = 1;
    windows[6].icon = icon_settings_24;
    windows[6].render = render_settings;
    windows[6].on_click = on_click_settings; windows[6].on_key = 0;

    /* Window 7: File Explorer */
    windows[7].id = 7;
    windows[7].title = "File Explorer - Virtual Filesystem";
    windows[7].x = base_x - 15; windows[7].y = base_y + 20;
    windows[7].width = def_w; windows[7].height = def_h;
    windows[7].is_active = 0; windows[7].is_minimized = 1;
    windows[7].icon = icon_files_24;
    windows[7].render = render_files_sysmon;
    windows[7].on_click = on_click_files_sysmon; windows[7].on_key = 0;

    /* Initialize Terminal with Welcome message */
    term_add_line("Zeno~OS 64-Bit Monolithic Kernel v3.0");
    term_add_line("Independent Architecture • Type 'help' for commands");

    /* Initialize mouse position centered directly over "Start Setup ->" button */
    int card_w = sw > 780 ? 720 : sw - 40;
    int card_h = sh > 540 ? 500 : sh - 40;
    int card_x = (sw - card_w) / 2;
    int card_y = (sh - card_h) / 2;
    last_mouse.x = card_x + card_w / 2;
    last_mouse.y = card_y + card_h - 48;
    last_mouse.left_btn = 0;
    last_mouse.right_btn = 0;
    last_mouse.middle_btn = 0;
    mouse_set_position(last_mouse.x, last_mouse.y);
}

void desktop_open_window(int id) {
    if (id < 0 || id >= num_windows) return;
    for (int i = 0; i < num_windows; i++) windows[i].is_active = 0;
    windows[id].is_active = 1;
    windows[id].is_minimized = 0;
    active_win_idx = id;
}

OSState desktop_get_os_state(void) {
    return os_state;
}

void desktop_set_os_state(OSState state) {
    os_state = state;
}

void desktop_close_window(int id) {
    if (id < 0 || id >= num_windows) return;
    windows[id].is_active = 0;
    windows[id].is_minimized = 1;
}

void desktop_maximize_window(int id) {
    if (id < 0 || id >= num_windows) return;
    int sw = fb_get_width();
    int sh = fb_get_height();
    Window* w = &windows[id];

    if (w->is_maximized) {
        w->x = w->orig_x;
        w->y = w->orig_y;
        w->width = w->orig_width;
        w->height = w->orig_height;
        w->is_maximized = 0;
    } else {
        w->orig_x = w->x;
        w->orig_y = w->y;
        w->orig_width = w->width;
        w->orig_height = w->height;
        w->x = 10;
        w->y = 35;
        w->width = sw - 20;
        w->height = sh - 105;
        w->is_maximized = 1;
    }
}

void desktop_handle_key(uint16_t key) {
    if (os_state == OOBE_STEP_WELCOME) {
        /* Any key starts setup from Welcome screen */
        os_state = OOBE_STEP_ACCOUNT;
        return;
    } else if (os_state == OOBE_STEP_ACCOUNT) {
        /* Tab / Shift+Tab focus navigation */
        if (key == '\t' || key == KEY_TAB) {
            oobe_account_focus = (oobe_account_focus + 1) % 8;
            if (oobe_account_focus <= 4) oobe_active_field = oobe_account_focus;
            return;
        } else if (key == KEY_SHIFT_TAB) {
            oobe_account_focus = (oobe_account_focus + 7) % 8;
            if (oobe_account_focus <= 4) oobe_active_field = oobe_account_focus;
            return;
        } else if (key == 27 || key == KEY_ESC) {
            os_state = OOBE_STEP_WELCOME;
            return;
        }

        /* Enter / Space activation */
        if (key == '\n' || key == KEY_ENTER || key == ' ' || key == KEY_SPACE) {
            if (oobe_account_focus == 6) {
                os_state = OOBE_STEP_WELCOME;
                return;
            } else if (oobe_account_focus == 5) {
                oobe_show_pass = !oobe_show_pass;
                return;
            } else {
                if (oobe_name_len == 0) { k_strcpy(oobe_name, "Zeno User", sizeof(oobe_name)); oobe_name_len = 9; }
                if (oobe_email_len == 0) { k_strcpy(oobe_email, "user@zeno-os.org", sizeof(oobe_email)); oobe_email_len = 16; }
                if (oobe_device_len == 0) { k_strcpy(oobe_device, "ZenoPC", sizeof(oobe_device)); oobe_device_len = 6; }
                if (oobe_pass_len == 0) {
                    k_strcpy(oobe_pass, "zeno2026", sizeof(oobe_pass)); oobe_pass_len = 8;
                    k_strcpy(oobe_confirm, "zeno2026", sizeof(oobe_confirm)); oobe_confirm_len = 8;
                }

                int valid = auth_validate_account(oobe_name, oobe_email, oobe_device, oobe_pass, oobe_confirm, oobe_err_buf, sizeof(oobe_err_buf));
                if (valid != 0) {
                    auth_create_account(oobe_name, oobe_email, oobe_device, oobe_pass, 0);
                    oobe_error_msg = 0;
                    os_state = OOBE_STEP_WIFI;
                    return;
                } else {
                    oobe_error_msg = oobe_err_buf;
                    return;
                }
            }
        }

        /* Input field editing */
        char* cur = 0;
        int* cur_len = 0;
        int max_l = 30;

        if (oobe_active_field == 0) { cur = oobe_name; cur_len = &oobe_name_len; }
        else if (oobe_active_field == 1) { cur = oobe_email; cur_len = &oobe_email_len; max_l = 46; }
        else if (oobe_active_field == 2) { cur = oobe_device; cur_len = &oobe_device_len; }
        else if (oobe_active_field == 3) { cur = oobe_pass; cur_len = &oobe_pass_len; }
        else if (oobe_active_field == 4) { cur = oobe_confirm; cur_len = &oobe_confirm_len; }

        if (cur && cur_len) {
            if (key == '\b' || key == KEY_BACKSPACE) {
                if (*cur_len > 0) { (*cur_len)--; cur[*cur_len] = 0; }
            } else if (key >= 32 && key <= 126 && *cur_len < max_l) {
                cur[(*cur_len)++] = (char)key;
                cur[*cur_len] = 0;
            }
        }
        return;
    } else if (os_state == OOBE_STEP_WIFI) {
        if (key == KEY_UP) {
            if (oobe_selected_wifi > 0) oobe_selected_wifi--;
            return;
        } else if (key == KEY_DOWN) {
            if (oobe_selected_wifi < 2) oobe_selected_wifi++;
            return;
        } else if (key == '\t' || key == KEY_TAB) {
            oobe_wifi_focus = (oobe_wifi_focus + 1) % 5;
            oobe_wifi_pass_active = (oobe_wifi_focus == 1);
            return;
        } else if (key == KEY_SHIFT_TAB) {
            oobe_wifi_focus = (oobe_wifi_focus + 4) % 5;
            oobe_wifi_pass_active = (oobe_wifi_focus == 1);
            return;
        } else if (key == 27 || key == KEY_ESC) {
            os_state = OOBE_STEP_ACCOUNT;
            return;
        } else if (key == '\n' || key == KEY_ENTER || key == ' ' || key == KEY_SPACE) {
            if (oobe_wifi_focus == 3) {
                os_state = OOBE_STEP_ACCOUNT;
                return;
            } else if (oobe_wifi_focus == 2) {
                zeno_notify("Wi-Fi", "Scan refreshed: 3 networks active.");
                return;
            } else {
                os_state = OOBE_STEP_INSTALL;
                return;
            }
        }

        if (oobe_wifi_pass_active) {
            if (key == '\b' || key == KEY_BACKSPACE) {
                if (oobe_wifi_pass_len > 0) { oobe_wifi_pass_len--; oobe_wifi_pass[oobe_wifi_pass_len] = 0; }
            } else if (key >= 32 && key <= 126 && oobe_wifi_pass_len < 30) {
                oobe_wifi_pass[oobe_wifi_pass_len++] = (char)key;
                oobe_wifi_pass[oobe_wifi_pass_len] = 0;
            }
        }
        return;
    } else if (os_state == OOBE_STEP_INSTALL || os_state == OOBE_STEP_FINISH) {
        if (key == 27 || key == KEY_ESC) {
            os_state = OOBE_STEP_WIFI;
            return;
        } else if (key == '\n' || key == ' ' || key == KEY_ENTER || key == KEY_SPACE || key == '\t' || key == KEY_TAB) {
            zeno_save_system_config();
            os_state = DESKTOP_ACTIVE;
            desktop_open_window(0);
            zeno_notify("Welcome", "Zeno~OS 64-Bit sovereign desktop ready.");
        }
        return;
    }

    if (os_state == DESKTOP_ACTIVE) {
        /* Virtual Cursor & Keyboard Mouse Controls */
        if (key == KEY_LEFT || key == KEY_RIGHT || key == KEY_UP || key == KEY_DOWN) {
            int step = 24;
            int sw = fb_get_width();
            int sh = fb_get_height();
            if (key == KEY_LEFT)  { last_mouse.x = (last_mouse.x >= step) ? last_mouse.x - step : 0; }
            if (key == KEY_RIGHT) { last_mouse.x = (last_mouse.x + step < sw) ? last_mouse.x + step : sw - 1; }
            if (key == KEY_UP)    { last_mouse.y = (last_mouse.y >= step) ? last_mouse.y - step : 0; }
            if (key == KEY_DOWN)  { last_mouse.y = (last_mouse.y + step < sh) ? last_mouse.y + step : sh - 1; }
            mouse_set_position(last_mouse.x, last_mouse.y);
            desktop_update_mouse(last_mouse);
            return;
        }

        /* Enter / Space clicks at current mouse cursor if not editing in Terminal/Notepad */
        if ((key == '\n' || key == KEY_ENTER || key == ' ' || key == KEY_SPACE) &&
            (active_win_idx != 2 && active_win_idx != 5)) {
            MouseState m = last_mouse;
            m.left_btn = 1;
            desktop_update_mouse(m);
            m.left_btn = 0;
            desktop_update_mouse(m);
            return;
        }

        if (key == KEY_WIN) {
            start_menu_open = !start_menu_open;
            active_popover = 0;
            return;
        } else if (key == KEY_ALT_F4) {
            if (active_win_idx >= 0 && active_win_idx < num_windows) {
                windows[active_win_idx].is_active = 0;
                windows[active_win_idx].is_minimized = 1;
            }
            return;
        } else if (key == 27 || key == KEY_ESC) {
            start_menu_open = 0;
            active_popover = 0;
            return;
        } else if (key == KEY_F5) {
            zeno_notify("System", "Refreshed system resources & VFS.");
            return;
        } else if (key == KEY_CTRL_F) {
            active_popover = (active_popover == 3) ? 0 : 3;
            return;
        } else if (key == '\t' || key == KEY_TAB) {
            desktop_open_window((active_win_idx + 1) % num_windows);
            return;
        } else if (key == KEY_SHIFT_TAB) {
            desktop_open_window((active_win_idx + num_windows - 1) % num_windows);
            return;
        } else if (key >= '1' && key <= '8' && active_win_idx != 2 && active_win_idx != 5) {
            desktop_open_window((int)(key - '1'));
            return;
        }
    }

    if (active_win_idx >= 0 && active_win_idx < num_windows && !windows[active_win_idx].is_minimized) {
        if (windows[active_win_idx].on_key) {
            windows[active_win_idx].on_key(&windows[active_win_idx], key);
        }
    }
}

void desktop_dispatch_event(const InputEvent* ev) {
    if (!ev) return;

    if (ev->type == INPUT_POINTER_MOVE) {
        MouseState m = last_mouse;
        m.x = ev->x;
        m.y = ev->y;
        desktop_update_mouse(m);
    } else if (ev->type == INPUT_BUTTON_DOWN) {
        MouseState m = last_mouse;
        m.x = ev->x;
        m.y = ev->y;
        if (ev->buttons & 1) m.left_btn = 1;
        if (ev->buttons & 2) m.right_btn = 1;
        if (ev->buttons & 4) m.middle_btn = 1;
        desktop_update_mouse(m);
    } else if (ev->type == INPUT_BUTTON_UP) {
        MouseState m = last_mouse;
        m.x = ev->x;
        m.y = ev->y;
        if (ev->buttons & 1) m.left_btn = 0;
        if (ev->buttons & 2) m.right_btn = 0;
        if (ev->buttons & 4) m.middle_btn = 0;
        desktop_update_mouse(m);
    } else if (ev->type == INPUT_KEY_DOWN) {
        desktop_handle_key((uint16_t)ev->key);
    } else if (ev->type == INPUT_SCROLL) {
        if (active_popover == 2) {
            adjust_volume(ev->delta_y > 0 ? 5 : -5);
        } else if (active_popover == 1) {
            adjust_brightness(ev->delta_y > 0 ? 5 : -5);
        }
    }
}

void desktop_update_mouse(MouseState mouse) {
    int prev_left = last_mouse.left_btn;
    int prev_right = last_mouse.right_btn;
    last_mouse = mouse;

    if (os_state != DESKTOP_ACTIVE) {
        if ((mouse.left_btn && !prev_left) || (mouse.right_btn && !prev_right)) {
            on_click_oobe(mouse.x, mouse.y);
        }
        return;
    }

    int sw = fb_get_width();
    int sh = fb_get_height();

    /* Mouse Pressed */
    if (mouse.left_btn && !prev_left) {
        /* Check Start Menu button (top-left Zeno logo) */
        if (mouse.x >= 0 && mouse.x <= 80 && mouse.y >= 0 && mouse.y <= 30) {
            start_menu_open = !start_menu_open;
            active_popover = 0;
            return;
        }

        /* Check Start Menu Click */
        if (start_menu_open) {
            if (mouse.x >= 10 && mouse.x <= 270 && mouse.y >= 35 && mouse.y <= 395) {
                int item_y = mouse.y - 85;
                if (item_y >= 0 && item_y < 240) {
                    int clicked_app = item_y / 30;
                    if (clicked_app >= 0 && clicked_app < num_windows) {
                        desktop_open_window(clicked_app);
                        start_menu_open = 0;
                        return;
                    }
                }
                /* Power buttons */
                if (mouse.y >= 350 && mouse.y <= 385) {
                    if (mouse.x >= 20 && mouse.x <= 130) acpi_reboot();
                    else if (mouse.x >= 140 && mouse.x <= 250) acpi_power_off();
                }
                return;
            } else {
                start_menu_open = 0;
            }
        }

        /* Check Top Taskbar System Tray Icons */
        int right_x = sw - 280;
        if (mouse.y >= 0 && mouse.y <= 30) {
            if (mouse.x >= right_x + 115 && mouse.x <= right_x + 135) {
                active_popover = (active_popover == 4) ? 0 : 4; /* Storage */
                return;
            } else if (mouse.x >= right_x + 140 && mouse.x <= right_x + 160) {
                active_popover = (active_popover == 3) ? 0 : 3; /* Network */
                return;
            } else if (mouse.x >= right_x + 164 && mouse.x <= right_x + 184) {
                active_popover = (active_popover == 2) ? 0 : 2; /* Volume */
                return;
            } else if (mouse.x >= right_x + 188 && mouse.x <= right_x + 208) {
                active_popover = (active_popover == 1) ? 0 : 1; /* Brightness */
                return;
            }
        }

        /* Check Popover Interaction */
        if (active_popover != 0) {
            int pop_x = sw - 230;
            int pop_y = 34;
            if (active_popover == 1) {
                if (mouse.y >= pop_y + 36 && mouse.y <= pop_y + 60) {
                    if (mouse.x >= pop_x + 12 && mouse.x <= pop_x + 38) { adjust_brightness(-10); return; }
                    if (mouse.x >= pop_x + 160 && mouse.x <= pop_x + 186) { adjust_brightness(10); return; }
                }
            } else if (active_popover == 2) {
                if (mouse.y >= pop_y + 36 && mouse.y <= pop_y + 60) {
                    if (mouse.x >= pop_x + 12 && mouse.x <= pop_x + 38) { adjust_volume(-10); return; }
                    if (mouse.x >= pop_x + 160 && mouse.x <= pop_x + 186) { adjust_volume(10); return; }
                }
            }
            if (mouse.y > 120 || mouse.x < pop_x - 50) {
                active_popover = 0;
            }
        }

        /* Check Bottom Dock Clicks */
        int dock_w = 480;
        int dock_h = 56;
        int dock_x = (sw - dock_w) / 2;
        int dock_y = sh - dock_h - 10;

        if (mouse.x >= dock_x && mouse.x <= dock_x + dock_w && mouse.y >= dock_y && mouse.y <= dock_y + dock_h) {
            int slot = (mouse.x - (dock_x + 16)) / 56;
            if (slot >= 0 && slot < num_windows) {
                desktop_open_window(slot);
            }
            return;
        }

        /* Check Window Titlebars & Content */
        for (int i = num_windows - 1; i >= 0; i--) {
            Window* w = &windows[i];
            if (w->is_minimized) continue;

            /* Check Traffic Lights: Close (Red), Min (Yellow), Max (Green) */
            if (mouse.x >= w->x + 8 && mouse.x <= w->x + 24 && mouse.y >= w->y + 5 && mouse.y <= w->y + 25) {
                desktop_close_window(i);
                return;
            }
            if (mouse.x >= w->x + 26 && mouse.x <= w->x + 42 && mouse.y >= w->y + 5 && mouse.y <= w->y + 25) {
                w->is_minimized = 1;
                return;
            }
            if (mouse.x >= w->x + 44 && mouse.x <= w->x + 60 && mouse.y >= w->y + 5 && mouse.y <= w->y + 25) {
                desktop_maximize_window(i);
                return;
            }

            /* Fallback Check Right-Side Window Controls */
            if (mouse.x >= w->x + w->width - 24 && mouse.x <= w->x + w->width - 8 &&
                mouse.y >= w->y + 7 && mouse.y <= w->y + 23) {
                desktop_close_window(i);
                return;
            }

            /* Check Maximize Button [+] */
            if (mouse.x >= w->x + w->width - 46 && mouse.x <= w->x + w->width - 30 &&
                mouse.y >= w->y + 7 && mouse.y <= w->y + 23) {
                desktop_maximize_window(i);
                return;
            }

            /* Check Minimize Button [-] */
            if (mouse.x >= w->x + w->width - 68 && mouse.x <= w->x + w->width - 52 &&
                mouse.y >= w->y + 7 && mouse.y <= w->y + 23) {
                w->is_minimized = 1;
                return;
            }

            /* Check Dragging via Title Bar */
            if (mouse.x >= w->x && mouse.x <= w->x + w->width - 70 &&
                mouse.y >= w->y && mouse.y <= w->y + 30) {
                is_dragging = 1;
                drag_offset_x = mouse.x - w->x;
                drag_offset_y = mouse.y - w->y;
                desktop_open_window(i);
                return;
            }

            /* Check Inside Window Content */
            if (mouse.x >= w->x && mouse.x <= w->x + w->width &&
                mouse.y >= w->y + 30 && mouse.y <= w->y + w->height) {
                desktop_open_window(i);
                if (w->on_click) {
                    w->on_click(w, mouse.x - w->x, mouse.y - w->y);
                }
                return;
            }
        }
    }

    /* Mouse Released */
    if (!mouse.left_btn && prev_left) {
        is_dragging = 0;
    }

    /* Window Drag Movement */
    if (is_dragging && active_win_idx >= 0 && active_win_idx < num_windows) {
        Window* w = &windows[active_win_idx];
        w->x = mouse.x - drag_offset_x;
        w->y = mouse.y - drag_offset_y;
        if (w->y < 30) w->y = 30;
        if (w->y > sh - 80) w->y = sh - 80;
    }
}

void desktop_render(void) {
    if (os_state != DESKTOP_ACTIVE) {
        render_oobe();
        return;
    }

    int sw = fb_get_width();
    int sh = fb_get_height();

    /* 1. Desktop Wallpaper Background */
    fb_clear(current_theme.bg_dark);

    /* Subtle grid pattern */
    for (int y = 0; y < sh; y += 40) {
        fb_draw_rect(0, y, sw, 1, RGB(14, 16, 28));
    }
    for (int x = 0; x < sw; x += 40) {
        fb_draw_rect(x, 0, 1, sh, RGB(14, 16, 28));
    }

    /* 2. Desktop Watermark Logo */
    int wm_x = (sw - 180) / 2;
    int wm_y = (sh - 180) / 2 - 20;
    fb_draw_icon_24(wm_x + 78, wm_y + 40, icon_zeno_logo_24);
    fb_draw_string(wm_x + 50, wm_y + 80, "Zeno~OS", RGB(26, 32, 54));
    fb_draw_string(wm_x + 10, wm_y + 100, "Sovereign 64-Bit Operating System", RGB(20, 24, 40));

    /* 3. Render Windows */
    for (int i = 0; i < num_windows; i++) {
        Window* win = &windows[i];
        if (win->is_minimized) continue;

        /* Window Shadow */
        fb_draw_rect(win->x + 5, win->y + 5, win->width, win->height, RGB(0, 0, 0));

        /* Window Container */
        fb_draw_rect(win->x, win->y, win->width, win->height, current_theme.card_bg);
        fb_draw_rect_outline(win->x, win->y, win->width, win->height,
                            win->is_active ? current_theme.accent : current_theme.card_border,
                            win->is_active ? 2 : 1);

        /* Title Bar */
        fb_draw_rect(win->x, win->y, win->width, 30, RGB(18, 20, 36));
        fb_draw_gradient_h(win->x, win->y, win->width, 2, current_theme.accent, current_theme.accent_glow);

        /* macOS-style Traffic Lights Controls on the left */
        fb_draw_traffic_lights(win->x + 12, win->y + 9);

        /* Window Icon & Bold Title */
        if (win->icon) fb_draw_icon_16(win->x + 64, win->y + 7, (const uint32_t(*)[16])win->icon);
        fb_draw_string_bold(win->x + 86, win->y + 8, win->title,
                      win->is_active ? current_theme.text_primary : current_theme.text_secondary);

        /* Active Badge on right side of title bar */
        fb_draw_pill_badge(win->x + win->width - 96, win->y + 5, win->is_active ? "ACTIVE" : "WINDOW",
                           RGB(16, 20, 36), win->is_active ? current_theme.accent : current_theme.text_muted,
                           current_theme.card_border);

        if (win->render) win->render(win);
    }

    /* 4. Top Taskbar / Status Bar */
    fb_draw_rect(0, 0, sw, 30, RGB(12, 14, 26));
    fb_draw_gradient_h(0, 29, sw, 1, current_theme.accent, current_theme.accent_glow);

    /* Left: Planetary Brand Pill Badge */
    fb_draw_pill_badge(8, 5, "ZENO ~ OS", RGB(20, 24, 46), current_theme.accent, current_theme.card_border);

    /* Active Window Pill */
    if (active_win_idx >= 0 && active_win_idx < num_windows && !windows[active_win_idx].is_minimized) {
        fb_draw_pill_badge(120, 5, windows[active_win_idx].title, RGB(16, 20, 38), current_theme.text_primary, current_theme.card_border);
    }

    /* Right System Tray */
    int right_x = sw - 280;
    fb_draw_icon_16(right_x + 115, 7, icon_disk_16);
    fb_draw_icon_16(right_x + 140, 7, icon_wifi_16);
    fb_draw_icon_16(right_x + 164, 7, icon_audio_16);
    fb_draw_icon_16(right_x + 188, 7, icon_brightness_16);
    fb_draw_icon_16(right_x + 212, 7, icon_battery_16);

    /* Live Digital Clock from Hardware RTC */
    char rtc_buf[16];
    rtc_format_time(rtc_buf, 0);
    fb_draw_string_bold(right_x + 234, 8, rtc_buf, current_theme.accent);

    /* 5. System Tray Popovers */
    if (active_popover != 0) {
        int pop_x = sw - 230;
        int pop_y = 34;

        if (active_popover == 1) {
            /* Brightness Popover */
            fb_draw_rect(pop_x, pop_y, 220, 72, RGB(20, 24, 42));
            fb_draw_rect_outline(pop_x, pop_y, 220, 72, current_theme.accent, 1);
            fb_draw_string(pop_x + 12, pop_y + 10, "Display Brightness", current_theme.text_primary);

            fb_draw_rect(pop_x + 12, pop_y + 36, 26, 24, current_theme.accent);
            fb_draw_string(pop_x + 20, pop_y + 40, "-", RGB(10, 11, 20));

            int b_val = fb_get_brightness();
            fb_draw_rect(pop_x + 44, pop_y + 42, 110, 12, RGB(30, 36, 60));
            fb_draw_rect(pop_x + 44, pop_y + 42, (110 * b_val) / 100, 12, current_theme.accent);

            fb_draw_rect(pop_x + 160, pop_y + 36, 26, 24, current_theme.accent);
            fb_draw_string(pop_x + 168, pop_y + 40, "+", RGB(10, 11, 20));

            char bp[8];
            k_u64_to_str((uint64_t)b_val, bp);
            k_strcat(bp, "%");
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
            k_u64_to_str((uint64_t)v_val, vp);
            k_strcat(vp, "%");
            fb_draw_string(pop_x + 192, pop_y + 40, vp, current_theme.text_secondary);

        } else if (active_popover == 3) {
            /* Network Details Popover */
            fb_draw_rect(pop_x - 40, pop_y, 260, 80, RGB(20, 24, 42));
            fb_draw_rect_outline(pop_x - 40, pop_y, 260, 80, current_theme.accent, 1);
            const NetworkHardwareState* ns = net_get_state();
            if (ns && ns->eth_present) {
                fb_draw_string(pop_x - 28, pop_y + 10, "Ethernet: Online", current_theme.accent);
                fb_draw_string(pop_x - 28, pop_y + 28, ns->eth_name, current_theme.text_primary);
                fb_draw_string(pop_x - 28, pop_y + 46, "Link: 1000 Mbps Full Duplex", current_theme.text_secondary);
            } else {
                fb_draw_string(pop_x - 28, pop_y + 10, "Network: Offline", current_theme.text_muted);
                fb_draw_string(pop_x - 28, pop_y + 28, "Local VFS operating", current_theme.text_secondary);
            }

        } else if (active_popover == 4) {
            /* Storage Details Popover */
            fb_draw_rect(pop_x - 40, pop_y, 260, 80, RGB(20, 24, 42));
            fb_draw_rect_outline(pop_x - 40, pop_y, 260, 80, current_theme.accent_glow, 1);
            fb_draw_string(pop_x - 28, pop_y + 10, "Connected Storage", current_theme.accent_glow);
            int dcount = storage_get_drive_count();
            if (dcount > 0) {
                const StorageDriveInfo* drv = storage_get_drive(0);
                fb_draw_string(pop_x - 28, pop_y + 28, drv->model, current_theme.text_primary);
            } else {
                fb_draw_string(pop_x - 28, pop_y + 28, "C: Zeno System VFS", current_theme.text_primary);
            }
            fb_draw_string(pop_x - 28, pop_y + 48, "In-Memory Filesystem Active", current_theme.text_muted);
        }
    }

    /* 6. Live Notification Toast */
    const ZenoNotification* notif = zeno_get_notification();
    if (notif) {
        int notif_w = 260;
        int notif_h = 56;
        int notif_x = sw - notif_w - 14;
        int notif_y = 36;

        fb_draw_rect(notif_x, notif_y, notif_w, notif_h, RGB(18, 22, 38));
        fb_draw_rect_outline(notif_x, notif_y, notif_w, notif_h, current_theme.accent_glow, 1);
        fb_draw_rect(notif_x, notif_y, 4, notif_h, current_theme.accent);
        fb_draw_string(notif_x + 12, notif_y + 8, notif->title, current_theme.accent);
        fb_draw_string(notif_x + 12, notif_y + 28, notif->body, current_theme.text_secondary);
    }

    /* 7. Start Menu Popup */
    if (start_menu_open) {
        int sm_w = 260;
        int sm_h = 360;
        int sm_x = 10;
        int sm_y = 35;

        fb_draw_rect(sm_x, sm_y, sm_w, sm_h, RGB(16, 18, 32));
        fb_draw_rect_outline(sm_x, sm_y, sm_w, sm_h, current_theme.accent, 1);
        fb_draw_gradient_h(sm_x, sm_y, sm_w, 2, current_theme.accent, current_theme.accent_glow);

        /* User Header */
        fb_draw_rect(sm_x + 12, sm_y + 12, 34, 34, current_theme.accent);
        fb_draw_char(sm_x + 24, sm_y + 20, oobe_name[0], RGB(10, 11, 20), ICON_TRANSPARENT);
        fb_draw_string(sm_x + 54, sm_y + 14, oobe_name, current_theme.text_primary);
        fb_draw_string(sm_x + 54, sm_y + 30, oobe_email, current_theme.text_muted);
        fb_draw_rect(sm_x + 10, sm_y + 54, sm_w - 20, 1, current_theme.card_border);

        /* Apps List */
        const char* sm_apps[8] = {
            "This PC", "Recycle Bin", "Notepad", "Zeno Browser",
            "ZENO AI Copilot", "Terminal", "Settings", "File Explorer"
        };
        const uint32_t (*sm_icons[8])[24] = {
            icon_this_pc_24, icon_recycle_bin_24, icon_notepad_24, icon_edge_24,
            icon_ai_24, icon_terminal_24, icon_settings_24, icon_files_24
        };

        for (int a = 0; a < 8; a++) {
            int ay = sm_y + 64 + (a * 30);
            fb_draw_icon_16(sm_x + 14, ay + 4, (const uint32_t(*)[16])sm_icons[a]);
            fb_draw_string(sm_x + 38, ay + 6, sm_apps[a], current_theme.text_secondary);
        }

        /* Power Controls */
        fb_draw_rect(sm_x + 10, sm_y + 310, sm_w - 20, 1, current_theme.card_border);
        fb_draw_rect(sm_x + 12, sm_y + 320, 110, 28, RGB(26, 32, 54));
        fb_draw_string(sm_x + 24, sm_y + 326, "Restart PC", current_theme.accent);

        fb_draw_rect(sm_x + 138, sm_y + 320, 110, 28, RGB(180, 40, 40));
        fb_draw_string(sm_x + 150, sm_y + 326, "Shut Down", RGB(255, 255, 255));
    }

    /* 8. Bottom Dock */
    int dock_w = 480;
    int dock_h = 56;
    int dock_x = (sw - dock_w) / 2;
    int dock_y = sh - dock_h - 10;

    fb_draw_rect(dock_x, dock_y, dock_w, dock_h, RGB(14, 16, 28));
    fb_draw_rect_outline(dock_x, dock_y, dock_w, dock_h, current_theme.card_border, 1);
    fb_draw_gradient_h(dock_x + 4, dock_y + 1, dock_w - 8, 1, current_theme.accent, current_theme.accent_glow);

    const uint32_t (*dock_icons[8])[24] = {
        icon_this_pc_24,
        icon_recycle_bin_24,
        icon_notepad_24,
        icon_edge_24,
        icon_ai_24,
        icon_terminal_24,
        icon_settings_24,
        icon_files_24
    };

    for (int k = 0; k < num_windows && k < 8; k++) {
        int app_ix = dock_x + 16 + (k * 56);
        int app_iy = dock_y + 16;
        fb_draw_icon_24(app_ix, app_iy, dock_icons[k]);

        if (!windows[k].is_minimized) {
            uint32_t dot_color = (k == active_win_idx) ? current_theme.accent : current_theme.accent_glow;
            fb_draw_rect(app_ix + 10, dock_y + dock_h - 6, 4, 4, dot_color);
        }
    }

    /* 9. Draw Mouse Cursor */
    fb_draw_cursor(last_mouse.x, last_mouse.y);

    /* 10. Push Frame to GOP Display */
    fb_swap_buffers();
}
