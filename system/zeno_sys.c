#include "zeno_sys.h"
#include "../drivers/audio/audio.h"
#include "../drivers/display/display.h"
#include "../drivers/acpi/acpi.h"
#include "../drivers/timer/pit.h"
#include "../drivers/network/net.h"
#include "../security/auth.h"
#include "../filesystem/vfs/vfs.h"
#include "../kernel/lib/kstring.h"

static ZenoNotification g_notif;
static ZenoLanguage     g_lang = LANG_ENGLISH;
static OptionalPackages g_pkgs = { 1, 1, 1, 1 };
static int              g_cpu_pct = 8;

void zeno_sys_init(void) {
    g_notif.active = 0;
    g_lang = LANG_ENGLISH;
    g_pkgs.installed_zeno_browser = 1;
    g_pkgs.installed_media_viewer = 1;
    g_pkgs.installed_dev_tools    = 1;
    g_pkgs.installed_zeno_ai      = 1;
}

void zeno_notify(const char* title, const char* body) {
    k_strcpy(g_notif.title, title, sizeof(g_notif.title));
    k_strcpy(g_notif.body,  body,  sizeof(g_notif.body));
    g_notif.expires_ms = pit_get_ms() + 4500;
    g_notif.active     = 1;
}

const ZenoNotification* zeno_get_notification(void) {
    return &g_notif;
}

void zeno_tick_notifications(uint64_t now_ms) {
    if (g_notif.active && now_ms >= g_notif.expires_ms) {
        g_notif.active = 0;
    }
}

void zeno_set_language(ZenoLanguage lang) {
    g_lang = lang;
}

ZenoLanguage zeno_get_language(void) {
    return g_lang;
}

OptionalPackages* zeno_get_packages(void) {
    return &g_pkgs;
}

void zeno_save_system_config(void) {
    const UserAccount* u = auth_get_active_user();
    char cfg[512];
    k_strcpy(cfg, "# Zeno~OS Sovereign System Profile\n", sizeof(cfg));
    if (u->valid) {
        k_strcat(cfg, "user=", sizeof(cfg));
        k_strcat(cfg, u->full_name, sizeof(cfg));
        k_strcat(cfg, "\nemail=", sizeof(cfg));
        k_strcat(cfg, u->email, sizeof(cfg));
        k_strcat(cfg, "\ndevice=", sizeof(cfg));
        k_strcat(cfg, u->device_name, sizeof(cfg));
        k_strcat(cfg, "\nsha256=", sizeof(cfg));
        k_strcat(cfg, u->password_hash_hex, sizeof(cfg));
        k_strcat(cfg, "\n", sizeof(cfg));
    }
    vfs_write_file("/etc/system.cfg", cfg, k_strlen(cfg));
}

int zeno_audio_set_volume(int volume) {
    audio_set_volume(volume);
    return audio_get_volume();
}

int zeno_display_set_brightness(int value) {
    display_set_brightness(value);
    return display_get_state()->software_brightness;
}

int zeno_power_shutdown(void) {
    acpi_power_off();
    return 0;
}

int zeno_power_reboot(void) {
    acpi_reboot();
    return 0;
}

void zeno_sys_record_busy(uint64_t us) {
    int pct = (int)(us / 100);
    if (pct < 3) pct = 3;
    if (pct > 96) pct = 96;
    g_cpu_pct = (g_cpu_pct * 3 + pct) / 4;
}

int zeno_sys_get_cpu_pct(void) {
    return g_cpu_pct;
}
