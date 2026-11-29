#ifndef ZENO_BATTERY_H
#define ZENO_BATTERY_H

#include <stdint.h>

typedef struct {
    int      present;
    int      charging;
    int      ac_online;
    uint32_t percent;
    uint32_t voltage_mv;
    char     status_str[32];
} BatteryStatus;

void                 battery_init(void);
const BatteryStatus* battery_get_status(void);
int                  battery_get_percent(void);
int                  battery_is_ac_online(void);

#endif /* ZENO_BATTERY_H */
