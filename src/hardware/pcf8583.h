#pragma once

#include <stdint.h>
#include <stdbool.h>


#define PCF8583_ADDRESS         0b10100000


typedef struct datetime_t {
        uint16_t year;                  // year = baseYear*4 + pcf8583.year
        uint8_t month;                  // month [1..12]
        uint8_t day;                    // day of month [1..31]
        uint8_t hour;                   // hour [0..23]
        uint8_t min;                    // minutes [0..59]
        uint8_t sec;                    // seconds [0..59]
        uint8_t hsec;                   // hseconds [0..99]
} datetime_t;


bool pcf8583_GetTime(datetime_t *dt);
bool pcf8583_SetTime(datetime_t *dt);
bool pcf8583_GetDate(datetime_t *dt);
bool pcf8583_SetDate(datetime_t *dt);

uint8_t pcf8583_DaysPerMonth(uint16_t year, uint8_t month);
uint8_t pcf8583_DayOfWeek(uint16_t year, uint16_t month, uint16_t day);
uint_farptr_t pcf8583_GetMonthName(uint8_t month);


/*****************************************************************************
                          КОРРЕКТИРОВКА ВРЕМЕНИ
 *****************************************************************************/

#define TIME_TO_CHECK           (10*60) // 10 минут

void time_init(void);
void time_check(void);
