#include "../config.h"

#include <stdio.h>
#include <stdlib.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>

#include "../hardware/pcf8583.h"
#include "pressure.h"
#include "../lcd.h"
#include "../fonts.h"
#include "../text.h"
#include "../lstdio.h"
#include "clock.h"


static const int16_t sincos[] PROGMEM = {
                         0,  17,  35,  52,  70,  87, 105, 122, 139, 156, 174, 191, 208, 225, 242, 259, 276, 292, 309, 326,
                       342, 358, 375, 391, 407, 423, 438, 454, 469, 485, 500, 515, 530, 545, 559, 574, 588, 602, 616, 629,
                       643, 656, 669, 682, 695, 707, 719, 731, 743, 755, 766, 777, 788, 799, 809, 819, 829, 839, 848, 857,
                       866, 875, 883, 891, 899, 906, 914, 921, 927, 934, 940, 946, 951, 956, 961, 966, 970, 974, 978, 982,
                       985, 988, 990, 993, 995, 996, 998, 999, 999,1000,1000,1000, 999, 999, 998, 996, 995, 993, 990, 988,
                       985, 982, 978, 974, 970, 966, 961, 956, 951, 946, 940, 934, 927, 921, 914, 906, 899, 891, 883, 875,
                       866, 857, 848, 839, 829, 819, 809, 799, 788, 777, 766, 755, 743, 731, 719, 707, 695, 682, 669, 656,
                       643, 629, 616, 602, 588, 574, 559, 545, 530, 515, 500, 485, 469, 454, 438, 423, 407, 391, 375, 358,
                       342, 326, 309, 292, 276, 259, 242, 225, 208, 191, 174, 156, 139, 122, 105,  87,  70,  52,  35,  17,
                         0, -17, -35, -52, -70, -87,-105,-122,-139,-156,-174,-191,-208,-225,-242,-259,-276,-292,-309,-326,
                      -342,-358,-375,-391,-407,-423,-438,-454,-469,-485,-500,-515,-530,-545,-559,-574,-588,-602,-616,-629,
                      -643,-656,-669,-682,-695,-707,-719,-731,-743,-755,-766,-777,-788,-799,-809,-819,-829,-839,-848,-857,
                      -866,-875,-883,-891,-899,-906,-914,-921,-927,-934,-940,-946,-951,-956,-961,-966,-970,-974,-978,-982,
                      -985,-988,-990,-993,-995,-996,-998,-999,-999,-1000,-1000,-1000,-999,-999,-998,-996,-995,-993,-990,-988,
                      -985,-982,-978,-974,-970,-966,-961,-956,-951,-946,-940,-934,-927,-921,-914,-906,-899,-891,-883,-875,
                      -866,-857,-848,-839,-829,-819,-809,-799,-788,-777,-766,-755,-743,-731,-719,-707,-695,-682,-669,-656,
                      -643,-629,-616,-602,-588,-574,-559,-545,-530,-515,-500,-485,-469,-454,-438,-423,-407,-391,-375,-358,
                      -342,-326,-309,-292,-276,-259,-242,-225,-208,-191,-174,-156,-139,-122,-105, -87, -70, -52, -35, -17};

const char szFrmClock[] PROGMEM = {"%2u:%02u:%02u"};
const char szFrmDate[] PROGMEM = {"%2u/%02u/%02u"};


bool isClock;           // флаг наличия м/с часов

uint16_t clcBackGr;
uint16_t clcBordBkGr;   // цвет фона бордюра часиков
uint16_t clcFaceBkGr;   // цвет фона часиков
uint16_t clcArrowSec;   // цвет секундной стрелки
uint16_t clcArrow;      // цвет минутной и часовой стрелки
uint16_t clcHourLabel;  // цвет часовых меток
uint16_t clcMinLabel;   // цвет минутных меток
uint16_t clcDgText;     // цвет текста цифровых данных

uint8_t clksx, clksy, clkwidth, clkheight; // координаты и положение на экране
uint16_t osx,osy,omx,omy,ohx,ohy;
uint8_t centerx, centery;
uint8_t radius;
uint8_t oldsec;                         // предыдущее значение секунд


void clock_drawface(void);
void clock_drawarrow(void);


/*
  инициализация модуля радио
*/
bool clock_init(void)
{
    datetime_t dt;

    lxputs(FSTR("-clock.."));
    isClock = pcf8583_GetTime(&dt);
    if (isClock)
        lxputs(pgm_get_far_address(szOk));
    else
        lxputs(pgm_get_far_address(szBad));
    return isClock;
}


/*
  начало работы модуля
*/
void clock_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t ph;

    // подгружаем цвета
    clcBackGr   = eeprom_read_word(CLOCK_BACKGR);
    clcBordBkGr = eeprom_read_word(CLOCK_BKGRBORD);
    clcFaceBkGr = eeprom_read_word(CLOCK_BKGRFACE);
    clcArrowSec = eeprom_read_word(CLOCK_ARROWSEC);
    clcArrow    = eeprom_read_word(CLOCK_ARROW);
    clcHourLabel= eeprom_read_word(CLOCK_HOURLABEL);
    clcMinLabel = eeprom_read_word(CLOCK_MINLABEL);
    clcDgText   = eeprom_read_word(CLOCK_DGTEXT);

    ph = pressure_needHeight();
    pressure_start(x, y, w, ph);
    clksx = x;
    clksy = y+ph;
    clkwidth = w;
    clkheight = h - ph;
    if (w < clkheight)
        radius =  w / 2 - 3;
    else
        radius = clkheight / 2 - 3;
    ph = (clkheight - radius*2)/2+1;
    centerx = clksx + radius + 2;
    centery = clksy + radius + ph;
    osx = omx = ohx = centerx;
    osy = omy = ohy = centery;
    // отрисовываем часики
    clock_view();
}


/*
  функция этапа выполнения
*/
void clock_update(uint8_t key)
{
    datetime_t dt;

    if (isClock)
    {
        pcf8583_GetTime(&dt);
        if (oldsec != dt.sec)
            clock_drawarrow();
    }
    pressure_update();
}

/*
  функция предпросмотра для настройки цветов
*/

void clock_view(void)
{
    clock_drawface();
    clock_drawarrow();
}


int32_t _sin(int16_t angle)
{
    while (angle < 0)
        angle += 360;
    while (angle > 359)
        angle -= 360;
    return (int16_t) pgm_read_word_far(pgm_get_far_address(sincos)+angle*sizeof(sincos[0]));
}

int32_t _cos(int16_t angle)
{
    return _sin(angle+90);
}


/*
  отрисовка фона и "морды" часиков
*/
void clock_drawface(void)
{
    uint16_t i, x0, y0;

    fillRect(clksx, clksy, clkwidth, clkheight, clcBackGr);

    fillCircle(centerx, centery, radius, clcBordBkGr);
    fillCircle(centerx, centery, radius-5, clcFaceBkGr);
    // отрисовываем секундные метки
    for (i = 0; i < 360; i += 6)
    {
        x0 = centerx + ((radius-2)*_cos(i))/1000;
        y0 = centery + ((radius-2)*_sin(i))/1000;
        drawPixel(x0, y0, clcMinLabel);
    }
    // отрисовываем часовые метки
    for (i = 0; i < 360; i += 30)
    {
        x0 = centerx + ((radius-2)*_cos(i))/1000;
        y0 = centery + ((radius-2)*_sin(i))/1000;
        drawBigPixel(x0, y0, clcHourLabel, clcBordBkGr);
    }
}


/*
  отрисовка стрелок часов
*/
void clock_drawarrow(void)
{
    datetime_t dt;
    int16_t angle;
    uint8_t sx,sy,mx,my,hx,hy;

    uint8_t buff[12];
    uint8_t sbuf[12];

    if (isClock)
    {
        pcf8583_GetTime(&dt);
        pcf8583_GetDate(&dt);
    } else {
        dt.hour = 0;
        dt.min  = 15;
        dt.sec  = 35;
        dt.day  = 1;
        dt.month= 5;
        dt.year = 2022;
    }
    dt.year %= 100;
    // формируем строки времени и даты
    lxsprintf((char *) &buff[0], pgm_get_far_address(szFrmClock), dt.hour, dt.min, dt.sec);
    lxsprintf((char *) &sbuf[0], pgm_get_far_address(szFrmDate), dt.day, dt.month, dt.year);
    if (dt.hour > 12)
        (dt.hour -= 12);

    // calck new
    angle = (dt.sec*6)-90;
    sx = centerx + ((radius-6)*_cos(angle))/1000;
    sy = centery + ((radius-6)*_sin(angle))/1000;
    angle = (dt.min*6)-90;
    mx = centerx + ((radius-6)*_cos(angle))/1000;
    my = centery + ((radius-6)*_sin(angle))/1000;
    angle = (dt.hour*30)-90 + dt.min/2;
    hx = centerx + ((radius-12)*_cos(angle))/1000;
    hy = centery + ((radius-12)*_sin(angle))/1000;
    // delete old
    drawLine(centerx, centery, osx, osy, clcFaceBkGr);
    drawLine(centerx, centery, omx, omy, clcFaceBkGr);
    drawLine(centerx, centery, ohx, ohy, clcFaceBkGr);
    // draw new
    drawLine(centerx, centery, hx, hy, clcArrow);
    drawLine(centerx, centery, mx, my, clcArrow);
    drawLine(centerx, centery, sx, sy, clcArrowSec);
    osx = sx; osy = sy;
    omx = mx; omy = my;
    ohx = hx; ohy = hy;
    // draw numerical time
    selectFont(FONT_8x12);
    mx = (clksx + clkwidth - 2);
    hx = mx - getStringWidth(buff);
    hy = clksy + getFontHeight();
    sx = mx - getStringWidth(sbuf);
    sy = (clksy + clkheight) - getFontHeight()*2;
    drawString(buff, hx, hy, clcDgText, clcBackGr);
    drawString(sbuf, sx, sy, clcDgText, clcBackGr);

    oldsec = dt.sec;
}
