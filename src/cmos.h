#ifndef CMOS_H
#define CMOS_H

#include <stdint.h>

/* CMOS Donanim Portlari (Real Time Clock) */
#define CMOS_ADDR 0x70
#define CMOS_DATA 0x71

/* Canli verileri tutan yapı */
struct rtc_time {
    uint8_t second;
    uint8_t minute;
    uint8_t hour;
    uint8_t day;
    uint8_t month;
    uint16_t year;
};

void cmos_read_rtc(struct rtc_time* time);

#endif
