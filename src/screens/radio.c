#include "../config.h"

#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <avr/io.h>
#include <stdio.h>
#include <stdbool.h>
#include <util/delay.h>

#include "../lcd.h"
#include "../fonts.h"
#include "../text.h"
#include "../lstdio.h"
#include "../keyb.h"
#include "../wav.h"
#include "../hardware/5807m.h"
#include "pressure.h"

#include "radio.h"


void radio_insertChan(uint16_t freq);   // добавляет канал в список предопределенных
void radio_deleteChan(void);            // удаляет текущий канал из списка
uint16_t radio_getCurFreq(void);        // возвращает частоту текущего канала
void radio_setCurChan(int8_t incr);     // инкремент/декремент текущего канала


#define RADIO_MODE_CHAN         0
#define RADIO_MODE_MANUAL       1
#define VOLUME_HEIGHT           6       // высота полоски громкости


uint16_t radBackGr;             // цвет фона радио
uint16_t radFreqCol;            // цвет частоты
uint16_t radVolCol;             // цвет бара громкости
uint16_t radVolColDark;         // цвет бара громкости (оставшегося до полного)
uint16_t radStrengthCol;        // цвет полоски уровня сигнала
uint16_t radStatusCol;          // цвет строки подсказки


bool isRadio;
uint8_t radsx, radsy, radwidth, radheight;
uint8_t radMode;


void radio_drawfreq(void);
void radio_drawvolume(void);
void radio_drawstatus(void);
void radio_drawstrength(void);
void radio_redraw(bool bkgr);
void radio_begin(bool mute);


/*
  инициализация модуля радио
*/
bool radio_init(void)
{
    isRadio = false;
    lxputs(FSTR("-radio.."));
    if (rad_init())
    {
        lxputs(pgm_get_far_address(szOk));
        isRadio = true;
        // устанавливаем дефолтные значения
        radio_begin(true);
    } else {
        lxputs(pgm_get_far_address(szBad));
    }
    radio_stop();
    return isRadio;
}


/*
  начало работы модуля
*/
void radio_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t ph;

    DAC_POWER_ON();             // включаем питание усилителя
    radMode = RADIO_MODE_CHAN;  // по дефолту работаем с предопределенными каналами

    radBackGr = eeprom_read_word(RADIO_BACKGR);
    radFreqCol = eeprom_read_word(RADIO_FREQCOL);
    radVolCol = eeprom_read_word(RADIO_VOLUMECOL);
    radVolColDark = eeprom_read_word(RADIO_VOLDARK);
    radStrengthCol = eeprom_read_word(RADIO_STRENGTH);
    radStatusCol = eeprom_read_word(RADIO_STATUSCOL);

    ph = pressure_needHeight();
    pressure_start(x, y, w, ph);
    radsx = x;
    radsy = y+ph;
    radwidth = w;
    radheight = h - ph;
    if (isRadio)
    {
        rad_poweron();                  // включаем приемник
        radio_begin(false);
    }
    radio_redraw(true);
}

/*
  остановка работы модуля
*/
void radio_stop(void)
{
    DAC_POWER_OFF();            // выключаем питание усилителя
    if (isRadio)
        rad_poweroff();         // выключаем приемник
}

/*
  приостановка работы модуля без выключения усилителя
*/
void radio_pause(void)
{
    if (isRadio)
        rad_poweroff();         // выключаем приемник
}

/*
  функция предпросмотра для настройки цветов
*/
void radio_view(void)
{
    bool oldFlag;

    oldFlag = isRadio;
    isRadio = false;
    radio_redraw(true);
    isRadio = oldFlag;
}

/*
  старт/стоп модуля приемника
*/
void radio_begin(bool mute)
{
    uint8_t vol;
    if (!isRadio)
        return;
    vol = eeprom_read_byte(RADIO_VOLUME);
    if (vol)
    {
        if (vol > 15)
        {
            vol = 1;
            eeprom_write_byte(RADIO_VOLUME, vol);
        }
        rad_setVolume(vol);
    } else {
        mute = 1;
    }
    rad_setMute(mute);
    rad_setFrequency(radio_getCurFreq());
    rad_setMono(true);
    rad_setSoftMute(eeprom_read_byte(RADIO_SOFTMUTE));
    rad_setBassBoost(eeprom_read_byte(RADIO_BASSBOOST));
    rad_setBand(RADIO_BAND_FM);
    rad_setFrequency(radio_getCurFreq());
}


void radio_drawfreq(void)
{
    uint8_t buff[16], x, y, i;

    _delay_ms(50);              // выжидаем пока приемник установит частоту
    selectFont(FONT_12x18);
    y = radsy + getFontHeight()/3;
    // обновляем частоту
    if (isRadio)
        rad_formatFrequency((char *) buff);
    else
        lxsprintf((char *) buff, FSTR("000.00;<"));
    i = getStringWidth(buff);
    x = (radwidth - i) / 2;
    fillRect(radsx, y, x, getFontHeight(), radBackGr);
    x += radsx;
    drawString(buff, x, y, radFreqCol, radBackGr);
    x += i;
    fillRect(x, y, radwidth-x, getFontHeight(), radBackGr);
}

void radio_drawvolume(void)
{
    uint8_t i, x, y;
    uint8_t vol;

    selectFont(FONT_8x12);
    if (isRadio)
        vol = rad_getVolume();
    else
        vol = 7;
    i = vol;
    x = radsx + (radwidth - 6*15)/2;
    y = radsy + ( radheight - getFontHeight() - getFontHeight()/2 - VOLUME_HEIGHT);
    while (i)
    {
        fillRect(x, y, 4, VOLUME_HEIGHT, radVolCol);
        x += 6;
        i--;
    }
    i = 15-vol;
    while (i)
    {
        fillRect(x, y, 4, VOLUME_HEIGHT, radVolColDark);
        x += 6;
        i--;
    }

}

/*
  обновляет строку статуса
*/
void radio_drawstatus(void)
{
    uint8_t buff[17];

    selectFont(FONT_8x12);
    if (!isRadio)
    {
       lxsprintf((char *) &buff, FSTR(" NO RADIO FOUND "));
    } else {
        switch (radMode)
        {
            case RADIO_MODE_CHAN:
                    lxsprintf((char *) &buff, FSTR(" |CHAN~   {VOL} "));
                    break;
            case RADIO_MODE_MANUAL:
                    lxsprintf((char *) &buff, FSTR("|STEP~ {BRK SAV}"));
                    break;
        }
    }
    drawString((uint8_t *) &buff[0], radsx, radsy+radheight-getFontHeight(), radStatusCol, radBackGr);
}


/*
  обновляет показатель силы сигнала
*/
void radio_drawstrength(void)
{
    RADIO_INFO ri;
    uint8_t x, y;
    uint16_t col;

    // обновляем полосу уровня сигнала
    x = radsx + (radwidth - 4*3-1 - 1);
    y = radsy + 2 + (8-2);
    if (isRadio)
    {
        rad_getRadioInfo(&ri);
        _delay_ms(50);              // подождем стабилизации приемника
        rad_getRadioInfo(&ri);
    } else {
        ri.rssi = 30;
    }
    // 1 столбец
    if (ri.rssi > 2)
        col = radStrengthCol;
    else
        col = radBackGr;
    fillRect(x, y, 2, 2, col);
    x += 2+1;
    y -= 2;
    // 2 столбец
    if (ri.rssi > 5)
        col = radStrengthCol;
    else
        col = radBackGr;
    fillRect(x, y, 2, 4, col);
    x += 2+1;
    y -= 2;
    // 3 столбец
    if (ri.rssi > 11)
        col = radStrengthCol;
    else
        col = radBackGr;
    fillRect(x, y, 2, 6, col);
    x += 2+1;
    y -= 2;
    // 4 столбец
    if (ri.rssi > 26)
        col = radStrengthCol;
    else
        col = radBackGr;
    fillRect(x, y, 2, 8, col);
}


void radio_redraw(bool bkgr)
{
    if (bkgr)
        fillRect(radsx, radsy, radwidth, radheight, radBackGr);
    radio_drawfreq();         // обновляем частоту
    radio_drawvolume();       // выводим громкость
    radio_drawstatus();       // вводим строку информации
    radio_drawstrength();     // выводим индикаторы
}


void seek_manual_mode(void)
{
    RADIO_FREQ f;
    RADIO_INFO ri;
    uint8_t ch;

    radMode = RADIO_MODE_MANUAL;
    radio_drawstatus();
    // обновляем нижню строку

    f = radio_getCurFreq();
    while (f <= rad_getMaxFrequency() && f >= rad_getMinFrequency())
    {
        rad_setFrequency(f);
        _delay_ms(50);          // даем время на установку частоты
        radio_drawfreq();
        radio_drawstrength();
        rad_getRadioInfo(&ri);
        ch = 0;
        while (!ch)
        {
            ch = keyHit();
            switch (ch)
            {
                case KEY_UP:
                        // пробуем следующую частоту
                        f += rad_getFrequencyStep();
                        break;
                case KEY_DOWN:
                        // пробуем предыдущую частоту
                        f -= rad_getFrequencyStep();
                        break;
                case KEY_LEFT:
                        f = 0xFFFF;
                        while (keyHit());
                        break;
                case KEY_RIGHT:
                        // сохраняем
                        radio_insertChan(f);
                        while (keyHit());
                        break;
                case KEY_ENTER:
                        while (keyHit());
                        ch = 0;
                        break;
            }
        } // while (!ch)
    }
    radMode = RADIO_MODE_CHAN;
    rad_setFrequency(radio_getCurFreq());
    radio_redraw(false);
    while (keyHit());
}

/*
void seek_auto_mode(void)
{
    RADIO_INFO ri;
    RADIO_FREQ f, fLast;
    uint8_t n, ch;

    radMode = RADIO_MODE_AUTO;
    radio_drawstatus();
    // обновляем нижню строку
    f = rad_getMinFrequency();
    fLast = f;
    rad_setFrequency(f);
    _delay_ms(50);
    radio_drawfreq();
    radio_drawstrength();

    while (f <= rad_getMaxFrequency())
    {
        rad_seekUp(true);
//        rad_seekUp(false);
        _delay_ms(100);
        // ждем завершения поиска
        n = 0;
        while (n < 300/100)
        {
            rad_getRadioInfo(&ri);
            if (ri.tuned)
                break;
            _delay_ms(100);
            n++;
        }
        // проверяем, есть ли новая частота?
        f = rad_getFrequency();
        if (f <= fLast)
            break;
        // да, это новая частота
        fLast = f;
        radio_drawfreq();
        radio_drawstrength();
        if (ri.tuned && ri.rssi > 11)
        {
            // запрашиваем дальнейшие действия
            ch = 0;
            while (!ch)
            {
                ch = keyGet();
                switch (ch)
                {
                    case KEY_UP:
                            // пробуем следующую частоту
                            break;
                    case KEY_LEFT:
                            f = 0xFFFF;
                            while (keyHit());
                            break;
                    case KEY_RIGHT:
                            // сохраняем
                            radio_insertChan(f);
                            break;

                    case KEY_DOWN:
                    case KEY_ENTER:
                            ch = 0;
                            break;
                }
            } // while (!ch)
            while (keyHit());
        }
    }
    radMode = RADIO_MODE_CHAN;
    rad_setFrequency(radio_getCurFreq());
    radio_redraw(false);
    while (keyHit());
}
*/

void radio_update(uint8_t key)
{
    uint8_t ch;

    switch (key)
    {
        case KEY_LEFT:
                ch = 0;
                while (keyLeft())
                {
                    ch = rad_getVolume();
                    if (ch > 0)
                        rad_setVolume(--ch);
                    if (ch == 0)
                        rad_setMute(1);
                    radio_drawvolume();
                    _delay_ms(180);
                }
                eeprom_write_byte(RADIO_VOLUME, ch);
                break;
        case KEY_RIGHT:
                ch = 0;
                while (keyRight())
                {
                    ch = rad_getVolume();
                    if (ch == 0)
                        rad_setMute(0);
                    if (ch < 15)
                        rad_setVolume(++ch);
                    radio_drawvolume();
                    _delay_ms(180);
                }
                eeprom_write_byte(RADIO_VOLUME, ch);
                break;

        case KEY_UP:
        case KEY_DOWN:
                switch (keyGet())
                {
                    case KEY_UP:
                            while (keyUp());
                            radio_setCurChan(1);
                            rad_setFrequency(radio_getCurFreq());
                            radio_drawfreq();
                            radio_drawstrength();
                            break;
                    case KEY_DOWN:
                            while (keyDown());
                            radio_setCurChan(-1);
                            rad_setFrequency(radio_getCurFreq());
                            radio_drawfreq();
                            radio_drawstrength();
                            break;

                    case KEY_LUP:
                            // переключение режима каналов и режима ручного сканирования
                            seek_manual_mode();
                            while (keyHit());
                            break;
                    case KEY_LDOWN:
                            // удаление текущего канала
                            radio_deleteChan();
                            while (keyHit());
                            break;
                }
                break;
        default: pressure_update();
                 break;
    }
}


/*****************************************************************************

                               СПИСОК КАНАЛОВ

******************************************************************************/

/*
  очищает список каналов
*/
void radio_clearChan(void)
{
    eeprom_write_byte(RADIO_FREQSCNT, 0);
    eeprom_write_byte(RADIO_FREQSCUR, 0);
}

/*
  добавляет канал в список предопределенных
*/
void radio_insertChan(uint16_t freq)
{
    uint8_t max, cur, i, t;
    uint16_t n;

    max = (uint8_t) eeprom_read_byte(RADIO_FREQSCNT);
    cur = (uint8_t) eeprom_read_byte(RADIO_FREQSCUR);

    if (max == 0xff)
        return;                 // мест нет
    if (!max)
    {
        // это первая запись
        eeprom_write_word(RADIO_FREQS, freq);
        eeprom_write_byte(RADIO_FREQSCUR, 0);
        eeprom_write_byte(RADIO_FREQSCNT, 1);
        return;
    }
    // ищем первое большее значение
    i = 0;
    while (i < max)
    {
        n = (uint16_t) eeprom_read_word(RADIO_FREQS+i*2);
        if (n == freq)
            return;             // уже есть в списке, уходим
        if (n > freq)
            break;
        i++;
    }
    // нашли местечко
    if (i < max)
    {
        // сдвигаем список
        t = max-1;
        while (t >= i)
        {
            n = (uint16_t) eeprom_read_word(RADIO_FREQS+t*2);
            eeprom_write_word(RADIO_FREQS+(t+1)*2, n);
            if (t == 0)
                break;
            t--;
        }
        if (cur >= i)
            eeprom_write_byte(RADIO_FREQSCUR, cur+1);
    }
    // добавляем новое значение
    eeprom_write_word(RADIO_FREQS+i*2, freq);
    eeprom_write_byte(RADIO_FREQSCNT, max+1);
}

/*
  удаляет текущий канал из списка
*/
void radio_deleteChan(void)
{

}


uint16_t radio_getCurFreq(void)
{
    uint8_t max, cur;

    max = (uint8_t) eeprom_read_byte(RADIO_FREQSCNT);
    cur = (uint8_t) eeprom_read_byte(RADIO_FREQSCUR);
    if (max == 0)
        return rad_getMinFrequency();   // возвратим дефолтную частоту
    if (cur >= max)
    {
        cur = 0;
        eeprom_write_byte(RADIO_FREQSCUR, cur);
    }
    return (uint16_t) eeprom_read_word(RADIO_FREQS+cur*2);
}

void radio_setCurChan(int8_t incr)
{
    uint8_t max, cur;

    max = (uint8_t) eeprom_read_byte(RADIO_FREQSCNT);
    cur = (uint8_t) eeprom_read_byte(RADIO_FREQSCUR);
    if (incr > 0)
    {
        cur++;
        if (cur >= max)
            cur = 0;
    } else if (incr < 0)
    {
        if (cur == 0)
           cur = max;
        cur--;
    } else {
        return;
    }
    eeprom_write_byte(RADIO_FREQSCUR, cur);
}
