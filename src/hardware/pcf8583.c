#include "../config.h"

#include <avr/pgmspace.h>
#include <avr/eeprom.h>

#include "../timers.h"
#include "i2c.h"
#include "pcf8583.h"


// addresses of memory cells for PCF8583
#define PCF8583_REG_CONTROL             0
#define PCF8583_REG_HSECONDS            1
#define PCF8583_REG_SECONDS             2
#define PCF8583_REG_MINUTES             3
#define PCF8583_REG_HOURS               4
#define PCF8583_REG_YEAR_DAYS           5 // year or date
#define PCF8583_REG_MONTHS_WEEK_DAYS    6 // weekday or month
// адреса памяти под свободное использование
#define PCF8583_FREE_MEM                16
#define PCF8583_END_MEM                 255


uint16_t pcf8583_GetBaseYear(void)
{
    uint16_t base;

    base = eeprom_read_word(BASE_YEAR_OFFSET);
    if ((base < 2000/4) || (base > 2100/4))
        base = 2000/4;
    return base*4;
}

void pcf8583_SetBaseYear(uint16_t newYear)
{
    if ((newYear < 2000) || (newYear > 2100))
        newYear = 2000;
    newYear /= 4;
    eeprom_write_word(BASE_YEAR_OFFSET, newYear);
}


static uint8_t bcd2int(uint8_t val)
{
    return ((val >> 4) & 0x0F)*10 + (val & 0x0F);
}

static uint8_t int2bcd(uint8_t val)
{
    return ((val / 10) << 4) + val % 10;
}

/**
 * Получить значение времени из PCF8583
 */
bool pcf8583_GetTime(datetime_t *dt)
{
    i2c_init();

    if (!i2c_start())
    {
        return false;
    }

    if (!i2c_sendAddress(PCF8583_ADDRESS | I2C_WRITE) ||
        !i2c_sendByte(PCF8583_REG_HSECONDS) ||
        !i2c_stop() ||

        !i2c_start() ||
        !i2c_sendAddress(PCF8583_ADDRESS | I2C_READ) ||
        !i2c_receiveByteACK(&dt->hsec) ||
        !i2c_receiveByteACK(&dt->sec) ||
        !i2c_receiveByteACK(&dt->min) ||
        !i2c_receiveByteNACK(&dt->hour) ||
        !i2c_stop() )
    {
        i2c_stop();
        return false;
    }

    dt->hsec = bcd2int(dt->hsec);
    dt->sec = bcd2int(dt->sec);
    dt->min = bcd2int(dt->min);
    dt->hour = bcd2int(dt->hour);

    return true;
}

bool pcf8583_SetTime(datetime_t *dt)
{
    i2c_init();

    if (!i2c_start() ||
        !i2c_sendAddress(PCF8583_ADDRESS | I2C_WRITE) ||
        !i2c_sendByte(PCF8583_REG_HSECONDS) ||

        !i2c_sendByte(int2bcd(dt->hsec)) ||
        !i2c_sendByte(int2bcd(dt->sec)) ||
        !i2c_sendByte(int2bcd(dt->min)) ||
        !i2c_sendByte(int2bcd(dt->hour)) ||
        !i2c_stop())
    {
        i2c_stop();
        return false;
    }

    return true;
}


bool pcf8583_GetDate(datetime_t *dt)
{
    uint8_t b1, b2;

    i2c_init();

    if (!i2c_start())
    {
        return false;
    }

    if (!i2c_sendAddress(PCF8583_ADDRESS | I2C_WRITE) ||
        !i2c_sendByte(PCF8583_REG_YEAR_DAYS) ||
        !i2c_stop() ||

        !i2c_start() ||
        !i2c_sendAddress(PCF8583_ADDRESS | I2C_READ) ||
        !i2c_receiveByteACK(&b1) ||
        !i2c_receiveByteNACK(&b2) ||
        !i2c_stop() )
    {
        i2c_stop();
        return false;
    }

    dt->year = pcf8583_GetBaseYear() + ((b1 >> 6) & 0x3);
    dt->month = bcd2int(b2 & 0b00011111);
    dt->day = bcd2int(b1 & 0b00111111);

    return true;
}


bool pcf8583_SetDate(datetime_t *dt)
{
    uint8_t b1;
    uint8_t b2;

    i2c_init();
    pcf8583_SetBaseYear(dt->year);
    b1 = int2bcd(dt->day) | ( ((dt->year-pcf8583_GetBaseYear()) & 0x3) << 6);
    b2 = int2bcd(dt->month);

    if ( !i2c_start() ||
        !i2c_sendAddress(PCF8583_ADDRESS | I2C_WRITE) ||
        !i2c_sendByte(PCF8583_REG_YEAR_DAYS) ||

        !i2c_sendByte(b1) ||
        !i2c_sendByte(b2) ||
        !i2c_stop() )
    {
        i2c_stop();
        return false;
    }
    return true;
}


extern const uint_farptr_t monthnames[] PROGMEM;

uint_farptr_t pcf8583_GetMonthName(uint8_t month)
{
    if (month < 1 || month > 12)
        month = 1;
    return pgm_read_dword_far(pgm_get_far_address(monthnames)+(month-1)*sizeof(monthnames[0]));
}


/**
 * Возвращает количество дней в месяце
 */
uint8_t pcf8583_DaysPerMonth(uint16_t year, uint8_t month)
{
    uint8_t t;

    switch (month)
    {
        case 2: if ((year % 4) == 0)
                    t = 29;
                else
                    t = 28;
                if ( ((year % 100) == 0) && ((year % 400) != 0) )
                    t = 28;
                break;
        case 11:
        case 4:
        case 6:
        case 9: t = 30;
                break;
        default: t = 31;
                break;
    }
    return t;
}


uint8_t pcf8583_DayOfWeek(uint16_t year, uint16_t month, uint16_t day)
{
    long y,t;
    uint16_t m, d;
    uint8_t k;

    k = (14 - month) / 12;
    y = year - k;
    m = month + (12 * k) - 2;
    d = day;

    t = (7000+(y+d+y/4-y/100+y/400+(31*m)/12) + 6)%7;
    return t;
}


/*****************************************************************************
                          КОРРЕКТИРОВКА ВРЕМЕНИ
 *****************************************************************************/
static uint8_t curDay;
static uint16_t timeChk, timeMax;

/*
  инициализация корректировщика времени
*/
void time_init(void)
{
    datetime_t dt;
    pcf8583_GetDate(&dt);
    curDay = dt.day;
    // запускаем отсчет на проверку времени
    timer_inscnt(&timeChk);
    timeMax = timer_getspd()*TIME_TO_CHECK;
    timeChk = 0;
}


void time_correct(void)
{
    datetime_t dt;
    signed char sec, hsec;

    // делаем проверки
    sec = eeprom_read_byte(ADJUST_SEC);
    hsec = eeprom_read_byte(ADJUST_HSEC);
    if (sec == 0 && hsec == 0)
        return;
    if (sec < -59 || sec > 59 || hsec < 0 || hsec > 99)
        return;
    // корректируем
    pcf8583_GetTime(&dt);
    if (sec >= 0)
    {
        dt.hsec += hsec;
        if (dt.hsec > 99)
        {
            dt.hsec = dt.hsec - 100;
            sec++;
        }
        dt.sec += sec;
        if (dt.sec > 59)
        {
            dt.sec = dt.sec - 60;
            dt.min++;
            if (dt.min > 59)
            {
                dt.min = dt.min - 60;
                dt.hour++;
            }
        }
        pcf8583_SetTime(&dt);

    } else {
        sec = -sec;

        if (dt.hsec < hsec)
        {
            dt.hsec += 60;
            sec++;
        }
        dt.hsec = dt.hsec - hsec;
        if (dt.sec < sec)
        {
            dt.sec += 60;
            if (dt.min == 0)
            {
                dt.min = 59;
                dt.hour--;
            } else {
                dt.min--;
            }
        }
        dt.sec = dt.sec - sec;
        pcf8583_SetTime(&dt);
    }
}


void time_check(void)
{
    datetime_t dt;

    if (timeChk >= timeMax)
    {
        // подошло время проверить, не пора ли подкорректировать часики
        pcf8583_GetDate(&dt);
        if (curDay != dt.day)
        {
            pcf8583_GetTime(&dt);
            if (dt.hour == 1)
            {
                // выполняем процедуру корректировки
                time_correct();
                curDay = dt.day;
            }
        }
        timeChk = 0;
    }
}
