#include "../config.h"

#include <stdio.h>
#include <stdlib.h>
#include <avr/eeprom.h>

#include "../hardware/pcf8583.h"
#include "../lcd.h"
#include "../fonts.h"
#include "../text.h"
#include "../lstdio.h"
#include "calend.h"


#define CALEND_ROWADD   2               // количество добавляемых столбцов между рядами


uint8_t calsx, calsy, calwidth, calheight;
uint8_t day, month;
uint16_t year;

uint16_t dtcBackGr;     // общий цвет фона
uint16_t dtcMidWeek;    // цвет текста будних дней
uint16_t dtcWeekEnd;    // цвет текста выходных дней
uint16_t dtcEvenBkGr;   // цвет фона четных столбцов
uint16_t dtcOddBkGr;    // цвет фона нечетных столбцов
uint16_t dtcWeekBkGr;   // цвет фона названий дней недели
uint16_t dtcCurBkGr;    // цвет фона текущего дня

bool isCalend;          // флаг наличия м/с календаря


void calend_redraw(void);

/*
  инициализация модуля календаря
*/
bool calend_init(void)
{
    datetime_t dt;

    lxputs(FSTR("-calend.."));
    isCalend = pcf8583_GetDate(&dt);
    if (isCalend)
        lxputs(pgm_get_far_address(szOk));
    else
        lxputs(pgm_get_far_address(szBad));
    return isCalend;
}


/*
  начало работы модуля
*/
void calend_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t linew;

    // подгружаем цвета
    dtcBackGr   = eeprom_read_word(DATE_BACKGR);
    dtcMidWeek  = eeprom_read_word(DATE_MIDWEEK);
    dtcWeekEnd  = eeprom_read_word(DATE_WEEKEND);
    dtcEvenBkGr = eeprom_read_word(DATE_BKGREVEN);
    dtcOddBkGr  = eeprom_read_word(DATE_BKGRODD);
    dtcWeekBkGr = eeprom_read_word(DATE_BKGRWEEK);
    dtcCurBkGr  = eeprom_read_word(DATE_BKGRCUR);

    selectFont(FONT_8x9);
    linew = (CALEND_ROWADD*2+getFontWidth()*2)*7;
    if (w > linew)
        calsx = x + (w-linew)/2;
    else
        calsx = x;
    calsy = y;
    calwidth = w;
    calheight = h;

    calend_view();
}


/*
  функция этапа выполнения
*/
void calend_update(uint8_t key)
{
    datetime_t dt;

    if (isCalend)
    {
        pcf8583_GetDate(&dt);
        if (dt.day != day)
        {
            // пора обновляться
            calend_redraw();
        }
    }
}


/*
  функция предпросмотра для настройки цветов
*/
void calend_view(void)
{
    fillRect(calsx, calsy, calwidth, calheight, dtcBackGr);
    calend_redraw();
}


void calend_redraw(void)
{
    datetime_t dt;

    uint8_t buff[17];
    uint8_t x, y;
    uint16_t cbkgr, ctext;
    uint8_t DayOfMonth;
    uint8_t i, j;
    int8_t idxDay;


    if (isCalend)
    {
        if (!pcf8583_GetDate(&dt))
        {
            dt.year = 2000;
            dt.month = 1;
            dt.day = 1;
        }
    } else {
        dt.year = 2000;
        dt.month = 1;
        dt.day = 1;
    }
    year = dt.year;
    month = dt.month;
    day = dt.day;
    x = calsx;
    y = calsy;

    DayOfMonth = pcf8583_DaysPerMonth(year, month);
    idxDay = 1 - pcf8583_DayOfWeek(year, month, 1);

    selectFont(FONT_8x12);
    lxsprintf((char *) &buff[0], FSTR("%S, %u"), pcf8583_GetMonthName(month), year);
    drawString(buff, x, y, dtcMidWeek, dtcBackGr);
    y += getFontHeight();

    selectFont(FONT_8x9);

    // выводим названия дней недели
    for (i=0; i < 7; i++)
    {
        fillRect(x, y, 6, getFontHeight(), dtcWeekBkGr);
        x += 6;
        x += fillCharXY(x, y, '#'+i, dtcMidWeek, dtcWeekBkGr);
        fillRect(x, y, 5, getFontHeight(), dtcWeekBkGr);
        x += 5;
    }
    y += getFontHeight();

    for (j=0; j < 6; j++)
    {
        x = calsx;
        for (i=0; i < 7; i++)
        {
            if (i & 1)
                cbkgr = dtcEvenBkGr;
            else
                cbkgr = dtcOddBkGr;
            if (i < 5)
                ctext = dtcMidWeek;
            else
                ctext = dtcWeekEnd;
            fillRect(x, y, CALEND_ROWADD, getFontHeight(), cbkgr);
            x += CALEND_ROWADD;
            if ( (idxDay < 1) || (idxDay > DayOfMonth) )
            {
                // печатаем пустой элемент
                drawString((uint8_t *)"  ", x, y, ctext, cbkgr);
            } else {
                // печатаем день недели
                lxsprintf((char *) &buff[0], FSTR("%2u"), idxDay);

                if (idxDay == day)
                    // текущий день
                    drawString(&buff[0], x, y, cbkgr, dtcCurBkGr);
                else
                    // остальные дни
                    drawString(&buff[0], x, y, ctext, cbkgr);
            }
            idxDay++;
            // корректируем координаты
            x += getFontWidth()*2;
            fillRect(x, y, CALEND_ROWADD, getFontHeight(), cbkgr);
            x += CALEND_ROWADD;
        } // i
        y += getFontHeight();
    } // j
}

