#include "rtc.h"
#include "../../kernel/drivers/io.h"

#define CMOS_ADDR 0x70
#define CMOS_DATA 0x71

static uint8_t cmos_read(uint8_t reg) {
    outb(CMOS_ADDR, reg);
    return inb(CMOS_DATA);
}

static int cmos_updating(void) {
    outb(CMOS_ADDR, 0x0A);
    return (inb(CMOS_DATA) & 0x80) != 0;
}

static uint8_t bcd_to_bin(uint8_t bcd) {
    return (uint8_t)((bcd & 0x0F) + ((bcd >> 4) * 10));
}

void rtc_read(RtcDateTime* dt) {
    if (!dt) return;
    while (cmos_updating()) { }

    uint8_t sec   = cmos_read(0x00);
    uint8_t min   = cmos_read(0x02);
    uint8_t hr    = cmos_read(0x04);
    uint8_t day   = cmos_read(0x07);
    uint8_t mon   = cmos_read(0x08);
    uint8_t yr    = cmos_read(0x09);
    uint8_t reg_b = cmos_read(0x0B);

    if ((reg_b & 0x04) == 0) {
        sec = bcd_to_bin(sec);
        min = bcd_to_bin(min);
        hr  = (uint8_t)(bcd_to_bin(hr & 0x7F) | (hr & 0x80));
        day = bcd_to_bin(day);
        mon = bcd_to_bin(mon);
        yr  = bcd_to_bin(yr);
    }

    if ((reg_b & 0x02) == 0 && (hr & 0x80)) {
        hr = (uint8_t)(((hr & 0x7F) + 12) % 24);
    }

    dt->second = sec;
    dt->minute = min;
    dt->hour   = hr;
    dt->day    = day;
    dt->month  = mon;
    dt->year   = (uint16_t)(2000 + yr);
}

void rtc_format_time(char* out_buf, int show_seconds) {
    RtcDateTime dt;
    rtc_read(&dt);
    out_buf[0] = (char)('0' + (dt.hour / 10));
    out_buf[1] = (char)('0' + (dt.hour % 10));
    out_buf[2] = ':';
    out_buf[3] = (char)('0' + (dt.minute / 10));
    out_buf[4] = (char)('0' + (dt.minute % 10));
    if (show_seconds) {
        out_buf[5] = ':';
        out_buf[6] = (char)('0' + (dt.second / 10));
        out_buf[7] = (char)('0' + (dt.second % 10));
        out_buf[8] = 0;
    } else {
        out_buf[5] = 0;
    }
}

void rtc_format_datetime(char* out_buf) {
    RtcDateTime dt;
    rtc_read(&dt);
    /* YYYY-MM-DD HH:MM */
    out_buf[0] = (char)('0' + (dt.year / 1000) % 10);
    out_buf[1] = (char)('0' + (dt.year / 100) % 10);
    out_buf[2] = (char)('0' + (dt.year / 10) % 10);
    out_buf[3] = (char)('0' + dt.year % 10);
    out_buf[4] = '-';
    out_buf[5] = (char)('0' + (dt.month / 10));
    out_buf[6] = (char)('0' + (dt.month % 10));
    out_buf[7] = '-';
    out_buf[8] = (char)('0' + (dt.day / 10));
    out_buf[9] = (char)('0' + (dt.day % 10));
    out_buf[10] = ' ';
    out_buf[11] = (char)('0' + (dt.hour / 10));
    out_buf[12] = (char)('0' + (dt.hour % 10));
    out_buf[13] = ':';
    out_buf[14] = (char)('0' + (dt.minute / 10));
    out_buf[15] = (char)('0' + (dt.minute % 10));
    out_buf[16] = 0;
}
