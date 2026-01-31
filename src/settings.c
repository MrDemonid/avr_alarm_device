#include "config.h"

#include <avr/eeprom.h>
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "screens/calend.h"
#include "screens/clock.h"
#include "screens/dallas.h"
#include "screens/pressure.h"
#include "screens/radio.h"

#include "fonts.h"
#include "hardware/pcf8583.h"
#include "keyb.h"
#include "lcd.h"
#include "lstdio.h"
#include "text.h"

#include "ui.h"
#include "wav.h"

#include "fardata.h" // структуры меню
#include "settings.h"



typedef struct PROGMEM
{
    uint8_t id;
    uint_farptr_t szptr;
} stritem_t;


/*
  менюшки из fardata.s
  представляют собой структуру stritem_t (5 байт)
*/
extern const stritem_t mainmenu[] PROGMEM;
extern const stritem_t dallasmenu[] PROGMEM;
extern const stritem_t timemenu[] PROGMEM;
extern const stritem_t sndtmenu[] PROGMEM;
extern const stritem_t sndfmenu[] PROGMEM;
extern const stritem_t radiomenu[] PROGMEM;
extern const stritem_t onoffmenu[] PROGMEM;
extern const stritem_t colormenu[] PROGMEM;
extern const stritem_t temprmenu[] PROGMEM;
extern const stritem_t calendmenu[] PROGMEM;
extern const stritem_t pressuremenu[] PROGMEM;
extern const stritem_t radcolmenu[] PROGMEM;
extern const stritem_t clockmenu[] PROGMEM;


uint8_t menu_sx, menu_sy, menu_width;


void eeprom_read_string(uint8_t* offset, uint8_t* buff)
{
    uint8_t ch;
    uint16_t t;

    t = 0; // защита от зацикливания
    while (t < 259)
    {
        ch = eeprom_read_byte(offset++);
        *buff++ = ch;
        if ((!ch) || (ch == 0xFF))
            break;
        t++;
    }
    if (t >= 259)
        *buff = 0;
}

void eeprom_write_string(uint8_t* offset, uint8_t* buff)
{
    uint8_t ch;
    uint16_t t;

    t = 0; // защита от зацикливания
    while (t < 259)
    {
        ch = *buff++;
        eeprom_write_byte(offset++, ch);
        if ((!ch) || (ch == 0xFF))
            break;
        t++;
    }
    if (t >= 259)
        eeprom_write_byte(--offset, 0);
}


/*
  ==========================================================================
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  |||||||||||||||||||||||||||||| STRINGS MENU ||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ==========================================================================
*/


/*
  вывод выделенной строки меню
  на входе:
    elem - адрес структуры меню (stritem_t)
    idx  - индекс нужного элемента
*/
void mnu_selstr(const uint_farptr_t elem, uint8_t idx)
{
    uint8_t buff[17];
    uint8_t y;

    y = menu_sy + idx * getFontHeight();
    lxsprintf((char*)&buff[0], FSTR("%S"), pgm_read_dword_far(elem + 1 + idx * sizeof(stritem_t)));
    fillRect(menu_sx, y, menu_width, getFontHeight(), MENU_SELBKGR);
    drawString(buff, menu_sx, y, MENU_SELCOL, MENU_SELBKGR);
}


/*
  вывод строки меню
  на входе:
    elem - адрес структуры меню (stritem_t)
    idx  - индекс нужного элемента
*/
void mnu_normstr(const uint_farptr_t elem, uint8_t idx)
{
    uint8_t buff[17];
    uint8_t y;
    y = menu_sy + idx * getFontHeight();
    lxsprintf((char*)&buff[0], FSTR("%S"), pgm_read_dword_far(elem + 1 + idx * sizeof(stritem_t)));
    fillRect(menu_sx, y, menu_width, getFontHeight(), MENU_BACKGR);
    drawString(buff, menu_sx, y, MENU_STRING, MENU_BACKGR);
}

/*
  подсчитывает максимальную ширину для меню
  на входе:
    elems - адрес структуры меню (stritem_t)
    numstr- количество элементов (структур)
*/
uint8_t mnu_maxlength(const uint_farptr_t elems, uint8_t numstr)
{
    uint8_t buff[17];
    uint8_t i, t, w;

    w = 0;
    for (i = 0; i < numstr; i++)
    {
        lxsprintf((char*)&buff[0], FSTR("%S"), pgm_read_dword_far(elems + 1 + i * sizeof(stritem_t)));
        t = getStringWidth(buff);
        if (w < t)
            w = t;
    }
    return w;
}


uint8_t mnu_dostr(const uint_farptr_t elems, uint8_t count, uint8_t sel)
{
    uint8_t ch;
    uint8_t i;

    selectFont(FONT_8x12);
    // вычисляем макс. ширину
    menu_width = mnu_maxlength(elems, count);
    menu_sx = (LCD_WIDTH - menu_width) / 2;
    menu_sy = (LCD_HEIGHT - count * getFontHeight()) / 2;
    // отрисовываем
    fillScreen(MENU_SCRBKGR);
    for (i = 0; i < count; i++)
    {
        if (i == sel)
            mnu_selstr(elems, i);
        else
            mnu_normstr(elems, i);
    }

    // защита от случайного нажатия на enter
    while (keyEnter())
    {
    };
    _delay_ms(KEY_DELAY);
    // выбираем меню
    ch = 0;
    while (ch != KEY_LENTER)
    {
        ch = keyGet();
        switch (ch)
        {
        case KEY_UP:
            mnu_normstr(elems, sel);
            if (sel > 0)
                sel--;
            else
                sel = count - 1;
            mnu_selstr(elems, sel);
            break;
        case KEY_DOWN:
            mnu_normstr(elems, sel);
            sel++;
            if (sel >= count)
                sel = 0;
            mnu_selstr(elems, sel);
            break;
        case KEY_LEFT:
            if (sel > 0)
            {
                mnu_normstr(elems, sel);
                sel = 0;
                mnu_selstr(elems, sel);
            }
            break;
        case KEY_RIGHT:
            if ((sel + 1) < count)
            {
                mnu_normstr(elems, sel);
                sel = count - 1;
                mnu_selstr(elems, sel);
            }
            break;
        case KEY_ENTER:
            return (uint8_t)pgm_read_byte_far(elems + sel * sizeof(stritem_t));
        case KEY_LENTER:
            break;
        } // switch
    }
    return MMENU_EXIT;
}


/*
  ==========================================================================
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||| Датчик температуры |||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ==========================================================================
*/
void do_dallas(void)
{
    uint8_t op;

    op = DMENU_DEV1;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(dallasmenu), 5, op - DMENU_DEV1);
        // назначаем датчик для верхнего экрана
        switch (op)
        {
        case DMENU_DEV1:
        case DMENU_DEV2:
        case DMENU_DEV3:
            eeprom_write_byte(DALLAS_OFFSET, op - DMENU_DEV1);
            break;
        }
    }
}

/*
  ==========================================================================
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||| Радио ||||||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ==========================================================================
*/
void do_OnOff(uint8_t* eeprom)
{
    uint8_t op, n;

    n = eeprom_read_byte(eeprom);
    if (!n)
        n = 1;
    else
        n = 0;
    op = SWMENU_FIRSTITEM + n;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(onoffmenu), 3, op - SWMENU_FIRSTITEM);
        switch (op)
        {
        case SWMENU_ON:
            eeprom_write_byte(eeprom, 1);
            return;
        case SWMENU_OFF:
            eeprom_write_byte(eeprom, 0);
            return;
        }
    }
}

void do_radioset(void)
{
    uint8_t op;

    op = RADMENU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(radiomenu), 4, op - RADMENU_FIRSTITEM);
        switch (op)
        {
        case RADMENU_BASSBOOST:
            do_OnOff(RADIO_BASSBOOST);
            break;
        case RADMENU_SOFTMUTE:
            do_OnOff(RADIO_SOFTMUTE);
            break;
        case RADMENU_RSTCHAN:
            radio_clearChan();
            break;
        }
    }
}


/*
  ==========================================================================
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  |||||||||||||||||||||||||||| Календарь и часы ||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ==========================================================================
*/

typedef void (*void_proc_t)();


void draw_colbar(uint8_t x, uint8_t y, uint8_t col, bool sel)
{
    uint8_t buff[4];
    uint16_t c1, c2;
    uint8_t h, sy;

    selectFont(FONT_8x12);
    if (sel)
    {
        c1 = MENU_COLORSEL;
        c2 = MENU_COLORFSEL;
    }
    else
    {
        c1 = MENU_COLORNORM;
        c2 = MENU_COLORFREE;
    }
    lxsprintf((char*)buff, FSTR("%03u"), col);
    h = getFontHeight() - 4;
    sy = y + (getFontHeight() - h) / 2;

    if (col > 0)
        fillRect(x, sy, col, h, c1);
    if (col < 63)
        fillRect(x + col, sy, 63 - col, h, c2);
    drawString(buff, x + 64 + getFontWidth(), y, MENU_COLORNORM, MENU_SCRBKGR);
}

void do_selcolor(uint8_t h, uint16_t* eeprom, void_proc_t func, uint16_t* var)
{
    uint16_t color;
    uint8_t cols[3], sy[3], x, sel;
    uint8_t ch;

    selectFont(FONT_8x12);
    color = eeprom_read_word(eeprom);
    col2rgb(color, &cols[0], &cols[1], &cols[2]);
    // r = rrrrr000
    // g = gggggg00
    // b = bbbbb000
    // переводим в диапазон 0-63
    cols[0] >>= 2;
    cols[1] >>= 2;
    cols[2] >>= 2;
    // настраиваем координаты
    x = (LCD_WIDTH - 64 - getFontWidth() * 6) / 2;
    sy[0] = (h - getFontHeight() * 3) / 2;
    sy[1] = sy[0] + getFontHeight();
    sy[2] = sy[1] + getFontHeight();
    sel = 0;
    fillRect(0, 0, 128, 54, MENU_SCRBKGR);
    fillCharXY(x, sy[0], 'R', MENU_COLORNORM, MENU_SCRBKGR);
    fillCharXY(x, sy[1], 'G', MENU_COLORNORM, MENU_SCRBKGR);
    x += fillCharXY(x, sy[2], 'B', MENU_COLORNORM, MENU_SCRBKGR) + getFontWidth();
    func();
    draw_colbar(x, sy[0], cols[0], 1);
    draw_colbar(x, sy[1], cols[1], 0);
    draw_colbar(x, sy[2], cols[2], 0);
    // мучаем клавиатуру
    while (1)
    {
        ch = keyHit();
        switch (ch)
        {
        case KEY_LEFT:
            while (keyLeft())
            {
                if (cols[sel] > 0)
                {
                    cols[sel]--;
                    draw_colbar(x, sy[sel], cols[sel], 1);
                }
                color = rgb2col(cols[0] << 2, cols[1] << 2, cols[2] << 2);
                *var = color;
                func();
                _delay_ms(50);
            }
            break;

        case KEY_RIGHT:
            while (keyRight())
            {
                if (cols[sel] < 63)
                {
                    cols[sel]++;
                    draw_colbar(x, sy[sel], cols[sel], 1);
                }
                color = rgb2col(cols[0] << 2, cols[1] << 2, cols[2] << 2);
                *var = color;
                func();
                _delay_ms(50);
            }
            break;
        case KEY_UP:
            while (keyHit())
                ;
            draw_colbar(x, sy[sel], cols[sel], 0);
            if (sel == 0)
                sel = 2;
            else
                sel--;
            draw_colbar(x, sy[sel], cols[sel], 1);
            break;
        case KEY_DOWN:
            while (keyHit())
                ;
            draw_colbar(x, sy[sel], cols[sel], 0);
            sel++;
            if (sel > 2)
                sel = 0;
            draw_colbar(x, sy[sel], cols[sel], 1);
            break;

        case KEY_ENTER:
            ch = keyGet();
            if (ch == KEY_ENTER)
            {
                // сохраняем результат
                color = rgb2col(cols[0] << 2, cols[1] << 2, cols[2] << 2);
                eeprom_write_word(eeprom, color);
            }
            // не меняем результат
            return;
        }
    } // while
}


void do_calendcol(uint16_t* eeprom, uint16_t* var)
{
    calend_start(0, 53, 128, 128 - 53);
    do_selcolor(53, eeprom, &calend_view, var);
}

void do_pressurecol(uint16_t* eeprom, uint16_t* var)
{
    pressure_start(0, 53, 128, 128 - 53);
    do_selcolor(53, eeprom, &pressure_view, var);
}

void do_radiocol(uint16_t* eeprom, uint16_t* var)
{
    radio_start(0, 53, 128, 128 - 53);
    radio_stop();
    do_selcolor(53, eeprom, &radio_view, var);
    radio_stop();
}

void do_clockcol(uint16_t* eeprom, uint16_t* var)
{
    clock_start(0, 53, 128, 128 - 53);
    do_selcolor(53, eeprom, &clock_view, var);
}


void do_calend(void)
{
    uint8_t op;

    op = DTMNU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(calendmenu), 8, op - DTMNU_FIRSTITEM);
        // назначаем датчик для верхнего экрана
        switch (op)
        {
        case DTMNU_BACKGR:
            do_calendcol(DATE_BACKGR, &dtcBackGr);
            break;
        case DTMNU_MIDWEEK:
            do_calendcol(DATE_MIDWEEK, &dtcMidWeek);
            break;
        case DTMNU_WEEKEND:
            do_calendcol(DATE_WEEKEND, &dtcWeekEnd);
            break;
        case DTMNU_BKGREVEN:
            do_calendcol(DATE_BKGREVEN, &dtcEvenBkGr);
            break;
        case DTMNU_BKGRODD:
            do_calendcol(DATE_BKGRODD, &dtcOddBkGr);
            break;
        case DTMNU_BKGRWEEK:
            do_calendcol(DATE_BKGRWEEK, &dtcWeekBkGr);
            break;
        case DTMNU_BKGRCUR:
            do_calendcol(DATE_BKGRCUR, &dtcCurBkGr);
            break;
        }
    }
}


void do_pressure(void)
{
    uint8_t op;

    op = PRSMNU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(pressuremenu), 3, op - PRSMNU_FIRSTITEM);
        // назначаем датчик для верхнего экрана
        switch (op)
        {
        case PRSMNU_BACKGR:
            do_pressurecol(PRESSURE_BACKGR, &prsBackGr);
            break;
        case PRSMNU_TEXTCOL:
            do_pressurecol(PRESSURE_TEXTCOL, &prsForeGr);
            break;
        }
    }
}

void do_radio(void)
{
    uint8_t op;

    op = RDCMNU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(radcolmenu), 7, op - RDCMNU_FIRSTITEM);
        // назначаем датчик для верхнего экрана
        switch (op)
        {
        case RDCMNU_BACKGR:
            do_radiocol(RADIO_BACKGR, &radBackGr);
            break;
        case RDCMNU_FREQCOL:
            do_radiocol(RADIO_FREQCOL, &radFreqCol);
            break;
        case RDCMNU_VOLUMECOL:
            do_radiocol(RADIO_VOLUMECOL, &radVolCol);
            break;
        case RDCMNU_VOLDARKCOL:
            do_radiocol(RADIO_VOLDARK, &radVolColDark);
            break;
        case RDCMNU_STRENGTHCOL:
            do_radiocol(RADIO_STRENGTH, &radStrengthCol);
            break;
        case RDCMNU_STATUSCOL:
            do_radiocol(RADIO_STATUSCOL, &radStatusCol);
            break;
        }
    }
}

void do_clock(void)
{
    uint8_t op;

    op = CLMNU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(clockmenu), 8, op - CLMNU_FIRSTITEM);
        // назначаем датчик для верхнего экрана
        switch (op)
        {
        case CLMNU_BACKGR:
            do_clockcol(CLOCK_BACKGR, &clcBackGr);
            break;
        case CLMNU_BKGRBORD:
            do_clockcol(CLOCK_BKGRBORD, &clcBordBkGr);
            break;
        case CLMNU_BKGRFACE:
            do_clockcol(CLOCK_BKGRFACE, &clcFaceBkGr);
            break;
        case CLMNU_ARROWSEC:
            do_clockcol(CLOCK_ARROWSEC, &clcArrowSec);
            break;
        case CLMNU_ARROW:
            do_clockcol(CLOCK_ARROW, &clcArrow);
            break;
        case CLMNU_HOURLABEL:
            do_clockcol(CLOCK_HOURLABEL, &clcHourLabel);
            break;
        case CLMNU_MINLABEL:
            do_clockcol(CLOCK_MINLABEL, &clcMinLabel);
            break;
        }
    }
}

void do_dallascol(void)
{
    uint8_t op;

    op = DLSMNU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(temprmenu), 3, op - DLSMNU_FIRSTITEM);
        // назначаем датчик для верхнего экрана
        switch (op)
        {
        case DLSMNU_BACKGR:
            dallas_start(0, 53, 128, 128 - 53);
            do_selcolor(53, DALLAS_BACKGR, &dallas_view, &dlcBackGr);
            break;
        case DLSMNU_TEXT:
            dallas_start(0, 53, 128, 128 - 53);
            do_selcolor(53, DALLAS_COLOR, &dallas_view, &dlcText);
            break;
        }
    }
}

void do_colors(void)
{
    uint8_t op;

    op = COLMNU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(colormenu), 6, op - COLMNU_FIRSTITEM);
        // назначаем датчик для верхнего экрана
        switch (op)
        {
        case COLMNU_DALLAS:
            do_dallascol();
            break;
        case COLMNU_CALEND:
            do_calend();
            break;
        case COLMNU_PRESSURE:
            do_pressure();
            break;
        case COLMNU_RADIO:
            do_radio();
            break;
        case COLMNU_CLOCK:
            do_clock();
            break;
        }
    }
}


/*
  ==========================================================================
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  |||||||||||||||||||||||||||||| Звук тревоги ||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ==========================================================================
*/
void do_selsound(uint8_t* eeprom)
{
    uint8_t fname[260];
    char* p;
    uint8_t op;
    bool res;
    uint8_t vol;

    res = 0;
    op = FMENU_FILE;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(sndfmenu), 4, op - FMENU_FILE);
        switch (op)
        {
        // выбираем файл сигнала тревоги
        case FMENU_FILE:
            res = uiBrowser(fname);
            break;
        case FMENU_PLAY:
            if (!res)
            {
                // подгружаем дефолтный из EEPROM
                eeprom_read_string(eeprom, fname);
            }
            // проигрываем
            p = strrchr((char*)fname, '/');
            if (!p)
                p = (char*)&fname[0];
            else
                p++;
            drawMessageBox((uint8_t*)"play", (uint8_t*)p, COLOR_WHITE, COLOR_LIGHTCYAN, COLOR_MAGENTA);
            wav_volume(100);
            wav_play((char*)fname);
            vol = eeprom_read_byte(VOLUME_OFFSET);
            if (vol > 100)
            {
                vol = 100;
                eeprom_write_byte(VOLUME_OFFSET, vol);
            }
            wav_volume(vol);
            break;
        case MMENU_CANCEL:
            return;
        }
    }
    // сохраняем результат
    if (res)
        eeprom_write_string(eeprom, fname);
}


void do_sounds(void)
{
    uint8_t op;

    op = SMENU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(sndtmenu), 4, op - SMENU_FIRSTITEM);
        switch (op)
        {
        // выбираем файл сигнала тревоги
        case SMENU_CASH:
            do_selsound(SOUND_CASH);
            break;
        case SMENU_CHECKPNT:
            do_selsound(SOUND_CHECKPNT);
            break;
        case SMENU_STORAGE:
            do_selsound(SOUND_STORAGE);
            break;
        }
    }
}

/*
  ==========================================================================
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||| Громкость ||||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ==========================================================================
*/
void vol_redraw(uint8_t vol)
{
    if (vol > 0)
        fillRect(menu_sx, menu_sy, vol, 10, MENU_VOLUSED);
    if (vol < 100)
        fillRect(menu_sx + vol, menu_sy, 100 - vol, 10, MENU_VOLFREE);
}

// громкость от 0 до 100
void do_volume(void)
{
    uint8_t ch, vol;

    vol = eeprom_read_byte(VOLUME_OFFSET);
    if (vol > 100)
    {
        vol = 100;
        eeprom_write_byte(VOLUME_OFFSET, vol);
    }

    menu_width = 100 + 4 * 2;
    menu_sx = (LCD_WIDTH - menu_width) / 2;
    menu_sy = (LCD_HEIGHT - (10 + 4 * 2)) / 2;

    fillScreen(MENU_SCRBKGR);
    fillRect(menu_sx, menu_sy, menu_width, 10 + 4 * 2, MENU_BACKGR);
    menu_sx += 4;
    menu_sy += 4;
    vol_redraw(vol);
    // защита от случайного нажатия
    while (keyHit())
        ;
    while (1)
    {
        ch = keyHit();
        switch (ch)
        {
        case KEY_LEFT:
            while (keyLeft())
            {
                if (vol > 0)
                {
                    vol--;
                    vol_redraw(vol);
                }
                _delay_ms(70);
            }
            break;
        case KEY_RIGHT:
            while (keyRight())
            {
                if (vol < 100)
                {
                    vol++;
                    vol_redraw(vol);
                }
                _delay_ms(70);
            }
            break;
        case KEY_ENTER:
            ch = keyGet();
            if (ch == KEY_ENTER)
            {
                eeprom_write_byte(VOLUME_OFFSET, vol);
                wav_volume(vol);
            }
            return;
        }
    } // while
}


/*
  ==========================================================================
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  |||||||||||||||||||||||||||||| Дата и время ||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ==========================================================================
*/

typedef struct
{
    int16_t min;
    int16_t max;
} numitem_t;

typedef struct
{
    int16_t num;
    int16_t min;
    int16_t max;
    uint8_t x;
    uint8_t width;
} numcell_t;

const numitem_t dateset[] = {{1, 31}, {1, 12}, {2000, 2100}};
const numitem_t timeset[] = {{0, 23}, {0, 59}};
const numitem_t timeadj[] = {{-59, 59}, {0, 99}};


void num_redraw(numcell_t cells[], uint8_t count, uint8_t delim, uint8_t sel)
{
    uint8_t buff[17];
    uint8_t i, y;

    y = menu_sy + 4;
    for (i = 0; i < count; i++)
    {
        if (cells[i].min < 0)
            lxsprintf((char*)&buff[0], FSTR("%3d"), cells[i].num);
        else
            lxsprintf((char*)&buff[0], FSTR("%02d"), cells[i].num);
        if (i == sel)
            drawString(buff, menu_sx + cells[i].x, y, MENU_NUMBER, MENU_NUMSEL);
        else
            drawString(buff, menu_sx + cells[i].x, y, MENU_NUMBER, MENU_NUMBKGR);
        if (i + 1 < count)
        {
            // рисуем разделитель
            fillCharXY(menu_sx + cells[i].x + cells[i].width, y, delim, MENU_NUMBER, MENU_NUMBKGR);
        }
    }
}


bool do_datetime(uint_farptr_t title, const numitem_t items[], int16_t nums[], uint8_t count, uint8_t delim)
{
    uint8_t buff[16];
    numcell_t cells[3];
    uint8_t i, t;
    uint8_t sel;
    uint8_t ch;

    selectFont(FONT_8x12);
    // инициализируем структуры данных
    t = getFontWidth();
    for (i = 0; i < count; i++)
    {
        cells[i].max = items[i].max;
        cells[i].min = items[i].min;
        cells[i].num = nums[i];
        cells[i].x = t;

        if (cells[i].max < 100)
            t += 2 * getFontWidth();
        else
            t += 4 * getFontWidth();
        if (cells[i].min < 0) // возможны числа с минусом?
            t += getFontWidth();
        cells[i].width = t - cells[i].x;
        if (i + 1 < count)
            t += getCharWidth(delim);
    }
    menu_width = t + getFontWidth();
    menu_sx = (LCD_WIDTH - menu_width) / 2;
    t = getFontHeight() + 4 * 2;
    menu_sy = (LCD_WIDTH - t) / 2;
    // отрисовываем
    sel = 0;
    fillScreen(MENU_SCRBKGR);

    // выводим поля ввода
    fillRect(menu_sx, menu_sy, menu_width, t, MENU_BACKGR);
    num_redraw(cells, count, delim, sel);

    // выводим заголовок
    lxsprintf((char*)&buff[0], FSTR("%S"), title);
    t = getStringWidth(buff);
    drawString(buff, (LCD_WIDTH - t) / 2, getFontHeight() * 2, MENU_TITLETEXT, MENU_SCRBKGR);

    // мучаем клавиатуру
    while (1)
    {
        ch = keyHit();
        switch (ch)
        {
        case KEY_LEFT:
            while (keyHit())
                ;
            if (sel == 0)
                sel = count - 1;
            else
                sel--;
            num_redraw(cells, count, delim, sel);
            break;
        case KEY_RIGHT:
            while (keyHit())
                ;
            sel++;
            if (sel >= count)
                sel = 0;
            num_redraw(cells, count, delim, sel);
            break;
        case KEY_UP:
            while (keyUp())
            {
                if (cells[sel].num < cells[sel].max)
                    cells[sel].num++;
                else
                    cells[sel].num = cells[sel].min;
                num_redraw(cells, count, delim, sel);
                _delay_ms(200);
            }
            break;
        case KEY_DOWN:
            while (keyDown())
            {
                if (cells[sel].num > cells[sel].min)
                    cells[sel].num--;
                else
                    cells[sel].num = cells[sel].max;
                num_redraw(cells, count, delim, sel);
                _delay_ms(200);
            }
            break;

        case KEY_ENTER:
            ch = keyGet();
            if (ch == KEY_ENTER)
            {
                // сохраняем результат
                for (i = 0; i < count; i++)
                    nums[i] = cells[i].num;
                return 1;
            }
            // не меняем результат
            return 0;
        }
    } // while
    return 0;
}

void do_dateset(void)
{
    datetime_t dt;
    int16_t date[3];

    pcf8583_GetDate(&dt);
    date[0] = dt.day;
    date[1] = dt.month;
    date[2] = dt.year;

    if (do_datetime(FSTR("DD/MM/YYYY"), dateset, date, 3, '/'))
    {
        dt.day = date[0];
        dt.month = date[1];
        dt.year = date[2];
        pcf8583_SetDate(&dt);
    }
}

void do_timeset(void)
{
    datetime_t dt;
    int16_t time[2];

    pcf8583_GetTime(&dt);
    time[0] = dt.hour;
    time[1] = dt.min;

    if (do_datetime(FSTR("HH:MM"), timeset, time, 2, ':'))
    {
        dt.hour = time[0];
        dt.min = time[1];
        dt.sec = 0;
        dt.hsec = 0;
        pcf8583_SetTime(&dt);
    }
}

void do_timeadj(void)
{
    signed char ch;
    int16_t time[2];

    // читаем текущие настройки корректировки
    ch = eeprom_read_byte(ADJUST_SEC);
    if (ch < -59 || ch > 59)
    {
        ch = 0;
        eeprom_write_byte(ADJUST_SEC, ch);
    }
    time[0] = ch;
    ch = eeprom_read_byte(ADJUST_HSEC);
    if (ch < 0 || ch > 99)
    {
        ch = 0;
        eeprom_write_byte(ADJUST_HSEC, ch);
    }
    time[1] = ch;

    if (do_datetime(FSTR("MM:1/100 ms"), timeadj, time, 2, ':'))
    {
        eeprom_write_byte(ADJUST_SEC, (signed char)time[0]);
        eeprom_write_byte(ADJUST_HSEC, (unsigned char)time[1]);
    }
}

void do_time(void)
{
    uint8_t op;

    op = TMENU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(timemenu), 3, op - TMENU_FIRSTITEM);
        switch (op)
        {
        // выбираем файл сигнала тревоги
        case TMENU_SET:
            do_timeset();
            break;
        case TMENU_ADJ:
            do_timeadj();
            break;
        }
    }
}


/*
  ==========================================================================
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  |||||||||||||||||||||||||||||||| MAIN MENU |||||||||||||||||||||||||||||||
  ||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||||
  ==========================================================================
*/
void do_setup(void)
{
    uint8_t op;

    op = MMENU_FIRSTITEM;
    while (op != MMENU_EXIT)
    {
        op = mnu_dostr(pgm_get_far_address(mainmenu), 8, op - MMENU_FIRSTITEM);
        switch (op)
        {
        case MMENU_DALLAS:
            do_dallas();
            break;
        case MMENU_SOUNDS:
            do_sounds();
            break;
        case MMENU_VOLUMES:
            do_volume();
            break;
        case MMENU_DATE:
            do_dateset();
            break;
        case MMENU_TIME:
            do_time();
            break;
        case MMENU_COLORS:
            do_colors();
            break;
        case MMENU_RADIO:
            do_radioset();
            break;
        } // switch
    } // while
}
