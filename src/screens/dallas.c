#include "../config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>

#include "../hardware/ds18b20.h"
#include "../lcd.h"
#include "../fonts.h"
#include "../text.h"
#include "../timers.h"
#include "../lstdio.h"

#include "dallas.h"


uint16_t dlcText;       // цвет текста
uint16_t dlcBackGr;     // цвет фона

uint8_t curDallas;
uint8_t dlsx, dlsy, dlWidth, dlHeight;

static uint16_t dlTimerCnt, dlConvCnt;


void dallas_redraw(void);


/*
  инициализация модуля
*/
bool dallas_init(void)
{
    uint8_t n, i;

    n = dl_init();
    lxputs(FSTR("-dallas.."));
    if (n)
        lxputs(pgm_get_far_address(szOk));
    else
        lxprintf(FSTR("er:%u\n"), dl_getError());
    if (n)
    {
        timer_inscnt(&dlTimerCnt);
        timer_inscnt(&dlConvCnt);
        // вводим типы найденных датчиков
        for (i = 0; i < n; i++)
        {
            switch (dl_getID(i))
            {
                case 0x10: lxprintf(FSTR("  %u:18S20\n"), i);
                           break;
                case 0x28: lxprintf(FSTR("  %u:18B20\n"), i);
                           break;
                default:   lxprintf(FSTR("  %u:Unknown\n"), i);
                           break;
            }
        }
        dl_doRead();
    }
    return n;
}


/*
  начало работы модуля
*/
void dallas_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    dlcText   = eeprom_read_word(DALLAS_COLOR);
    dlcBackGr = eeprom_read_word(DALLAS_BACKGR);

    dlsx = x;
    dlsy = y;
    dlWidth = w;
    dlHeight = h;
    curDallas = eeprom_read_byte(DALLAS_OFFSET);
    if (curDallas >= dl_dsCnt())
    {
        curDallas = 0;
        eeprom_write_byte(DALLAS_OFFSET, curDallas);
    }
    dallas_view();
    dlTimerCnt = DALLAS_CONVERT;
    dlConvCnt = DALLAS_CONVERT;
}


/*
  функция этапа выполнения
*/
void dallas_update(uint8_t key)
{
    if (dl_dsCnt())
    {
        if (dlTimerCnt >= DALLAS_REFRESH)
        {
            dallas_redraw();
            dlTimerCnt = 0;
            dlConvCnt = 0;
        } else if (dlConvCnt >= DALLAS_CONVERT)
        {
            dl_doRead();
            dlConvCnt = 0;
        }
    }
}

/*
  функция предпросмотра для настройки цветов
*/
void dallas_view(void)
{
    fillRect(dlsx, dlsy, dlWidth, dlHeight, dlcBackGr);
    dallas_redraw();
}


void dallas_redraw(void)
{
    uint8_t sx;
    uint16_t len;
    int16_t t;
    int16_t r;
    uint8_t *pstr;
    uint8_t buff[8];

    selectFont(FONT_27x45);

    // получаем значение активного датчика
    pstr = &buff[0];
    if (!dl_dsCnt())
    {
        t = 999;
    } else {
        if (dl_read(curDallas) == 0)
            t = dl_conv();
        else
            t = 888;
    }
    if (t < 0)
    {
        t = -t;
        buff[0] = '-';
        pstr++;
    }
    if (t == 0)
    {
        lxsprintf((char*) &buff, FSTR("0/"));
    } else {
        r = t % 10;
        lxsprintf((char*) pstr, FSTR("%d.%u/"), t / 10, r);
    }

    // выводим на экран
    len = strlen((char *) buff);
    if (len)
        len--;
    len = getStringWidth(buff) + (len*3);
    if (len < dlWidth)
        sx = dlsx + (dlWidth-1) - len - 1;
    else
        sx = dlsx;
    fillRect(dlsx, dlsy+2, sx, getFontHeight(), dlcBackGr);
    drawTempr(buff, sx, dlsy+2, dlcText, dlcBackGr);
}

