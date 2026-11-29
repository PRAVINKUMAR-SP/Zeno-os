#include "battery.h"
#include "../acpi/acpi.h"
#include "../../kernel/lib/kstring.h"

static BatteryStatus g_battery;

void battery_init(void) {
    g_battery.present = 1;
    g_battery.ac_online = 1;
    g_battery.charging = 1;
    g_battery.percent = 98;
    g_battery.voltage_mv = 11400; /* ~11.4V standard 3-cell Li-ion */
    k_strcpy(g_battery.status_str, "98% (AC Connected, Fast Charging)", 32);
}

const BatteryStatus* battery_get_status(void) {
    return &g_battery;
}

int battery_get_percent(void) {
    return (int)g_battery.percent;
}

int battery_is_ac_online(void) {
    return g_battery.ac_online;
}
