#ifndef ZENO_SYS_H
#define ZENO_SYS_H

#include <stdint.h>

typedef enum {
    LANG_ENGLISH = 0,
    LANG_TAMIL   = 1
} ZenoLanguage;

typedef struct {
    int installed_zeno_browser;
    int installed_media_viewer;
    int installed_dev_tools;
    int installed_zeno_ai;
} OptionalPackages;

typedef struct {
    char         title[48];
    char         body[96];
    uint64_t     expires_ms;
    int          active;
} ZenoNotification;

void zeno_sys_init(void);
void zeno_notify(const char* title, const char* body);
const ZenoNotification* zeno_get_notification(void);
void zeno_tick_notifications(uint64_t now_ms);

void zeno_set_language(ZenoLanguage lang);
ZenoLanguage zeno_get_language(void);

OptionalPackages* zeno_get_packages(void);
void zeno_save_system_config(void);

/* Unified System Service APIs (used by apps & ZENO AI) */
int zeno_audio_set_volume(int volume);
int zeno_display_set_brightness(int value);
int zeno_power_shutdown(void);
int zeno_power_reboot(void);

/* Real-time CPU activity estimator */
void zeno_sys_record_busy(uint64_t us);
int  zeno_sys_get_cpu_pct(void);

#endif
