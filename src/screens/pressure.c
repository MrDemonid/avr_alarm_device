#include "../config.h"

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>

#include "../lcd.h"
#include "../fonts.h"
#include "../text.h"
#include "../timers.h"
#include "../lstdio.h"
#include "../hardware/bmp280.h"

#include "pressure.h"


uint16_t prsBackGr;             // цвет фона
uint16_t prsForeGr;             // цвет текста

bool isPressure;
static uint16_t prsTimerCnt;

uint8_t prSx, prSy;
uint8_t prWidth, prHeight;

/*
  перерисовка экрана (bkgr - флаг, нужно ли обновлять фон)
*/
void pressure_redraw(bool bkgr);


/*
  инициализация модуля барометра
*/
bool pressure_init(void)
{
    isPressure = false;
    lxputs(FSTR("-pressure.."));
    if (bmp_init())
    {
        isPressure = true;
        lxputs(pgm_get_far_address(szOk));
        timer_inscnt(&prsTimerCnt);
    } else {
        lxputs(pgm_get_far_address(szBad));
    }
    return isPressure;
}

/*
  начало работы модуля
*/
void pressure_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    prsBackGr = eeprom_read_word(PRESSURE_BACKGR);
    prsForeGr = eeprom_read_word(PRESSURE_TEXTCOL);
    prSx = x;
    prSy = y;
    prWidth = w;
    prHeight = h;

    pressure_redraw(true);
    prsTimerCnt = PRESSURE_REFRESH;
}

/*
  функция этапа выполнения
*/
void pressure_update(void)
{
    if (prsTimerCnt >= PRESSURE_REFRESH)
    {
        pressure_redraw(false);
        prsTimerCnt = 0;
    }
}

/*
  функция предпросмотра для настройки цветов
*/
void pressure_view(void)
{
    bool oldPresent;

    oldPresent = isPressure;
    isPressure = false;
    pressure_redraw(true);
    isPressure = oldPresent;
}

/*
  возвращает необходимую модулю высоту экрана
*/
uint8_t pressure_needHeight(void)
{
    selectFont(FONT_12x18);
    return getFontHeight()+2;
}


void pressure_redraw(bool bkgr)
{
    uint8_t pbuff[8];
    uint8_t tbuff[8];
    uint8_t len, x, tx;
    uint32_t press, tempr;
    uint16_t dint, drem;

    selectFont(FONT_12x18);
    if (isPressure)
    {
        tempr = bmp_temperature();
        press = bmp_pressure();
    } else {
        tempr = 0;
        press = 0;
    }
    // выводим давление
    dint = press / 10;
    drem = press - ((int32_t)dint*10);
    lxsprintf((char *) pbuff, FSTR("%u.%u"), dint, drem);
    dint = tempr / 100;
    drem = tempr - ((int32_t)dint*100);
    drem = (drem+5)/10;
    if (drem == 10)
        drem = 1;
    lxsprintf((char *) tbuff, FSTR("%d.%u"), dint, drem);
    // выводим
    if (bkgr)
        fillRect(prSx, prSy, prWidth, prHeight, prsBackGr);
    len = getStringWidth(pbuff);
    x = prSx+2;
    drawString(pbuff, x, prSy+2, prsForeGr, prsBackGr);
    x += len;
    tx = (prSx + prWidth) - getStringWidth(tbuff) - 2;
    fillRect(x, prSy, tx - x, getFontHeight()+2, prsBackGr);
    drawString(tbuff, tx, prSy+2, prsForeGr, prsBackGr);
}

