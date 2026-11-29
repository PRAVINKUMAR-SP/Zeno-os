#ifndef ZENO_RTC_H
#define ZENO_RTC_H

#include <stdint.h>

typedef struct {
    uint8_t  second;
    uint8_t  minute;
    uint8_t  hour;
    uint8_t  day;
    uint8_t  month;
    uint16_t year;
} RtcDateTime;

void rtc_read(RtcDateTime* dt);
void rtc_format_time(char* out_buf, int show_seconds);
void rtc_format_datetime(char* out_buf);

#endif
