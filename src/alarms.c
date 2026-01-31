#include "config.h"

#include <avr/io.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <stdint.h>
#include <stdbool.h>

#include "lcd.h"
#include "fonts.h"
#include "keyb.h"
#include "settings.h"
#include "wav.h"
#include "timers.h"

#include "bitmap/cash.h"
#include "bitmap/store.h"
#include "bitmap/chkpnt.h"

#include "alarms.h"

#include <avr/interrupt.h>


static uint8_t alarmFrame;
static uint16_t alarmLedTicks;
static uint8_t ledMask, ledStat;
static uint16_t minTicks;


void alarm_init(void)
{
    cli();
    // Отключаем JTAG (нужно выполнить дважды подряд)
    MCUCSR |= (1 << JTD);
    MCUCSR |= (1 << JTD);
    sei();

    // Отключаем АЦП
    ADCSRA &= ~(1 << ADEN);
    ACSR |= (1 << ACD);

    PORTF &= ~(ALARM_INPUT_MASK);
    PORTF |= LED_MASK;
    DDRF = LED_MASK;
}

uint8_t alarm_getsound(uint8_t pin, uint8_t *fname)
{
    if (pin & _BV(PIN_CHECKPNT))
    {
        eeprom_read_string(SOUND_CHECKPNT, fname);
        return 0;
    } else if (pin & _BV(PIN_CASH))
    {
        eeprom_read_string(SOUND_CASH, fname);
        return 1;
    } else {
        eeprom_read_string(SOUND_STORAGE, fname);
    }
    return 2;
}

uint8_t alarm_check(void)
{
    return ((~PINF) & (ALARM_INPUT_MASK));
}


void alarm_redraw(uint8_t pin)
{
    uint8_t n;
    uint8_t x, y, w, h, cnt, sy;
    uint_farptr_t p;

    // подсчитываем количество сигналов на входе тревожки
    cnt = 0;
    n = pin;
    while (n)
    {
        cnt++;
        n &= n-1;         // удаляем крайний справа бит
    }
    fillScreen(COLOR_RED);
    if (!cnt)
        return;
    cnt = LCD_HEIGHT / cnt;
    sy = 0;
    // отрисовываем кассу
    if (pin & _BV(PIN_CASH))
    {
        p = pgm_get_far_address(CASHImage);
        w = (uint8_t) pgm_read_byte_far(p);
        h = (uint8_t) pgm_read_byte_far(p+1);
        x = (LCD_WIDTH - w) / 2;
        y = sy + (cnt-h)/2;
        drawBitmap(x, y, p, COLOR_WHITE, COLOR_RED);
        sy += cnt;
    }
    // отрисовываем проходную
    if (pin & _BV(PIN_CHECKPNT))
    {
        p = pgm_get_far_address(CHKPNTImage);
        w = (uint8_t) pgm_read_byte_far(p);
        h = (uint8_t) pgm_read_byte_far(p+1);
        x = (LCD_WIDTH - w) / 2;
        y = sy + (cnt-h)/2;
        drawBitmap(x, y, p, COLOR_WHITE, COLOR_RED);
        sy += cnt;
    }
    // отрисовываем магазин
    if (pin & _BV(PIN_STORAGE))
    {
        p = pgm_get_far_address(STOREImage);
        w = (uint8_t) pgm_read_byte_far(p);
        h = (uint8_t) pgm_read_byte_far(p+1);
        x = (LCD_WIDTH - w) / 2;
        y = sy + (cnt-h)/2;
        drawBitmap(x, y, p, COLOR_WHITE, COLOR_RED);
    }
}

static __inline void alarm_set_leds(uint8_t pins)
{
    PORTF = pins & LED_MASK;
}


void alarm_run(uint8_t pin)
{
    uint8_t fname[260];
    uint8_t npin, snd, nsnd;
    uint16_t maxTicks;

    DAC_POWER_ON();             // включаем питание усилка

    alarmFrame = 1;
    maxTicks = timer_getspd() * MIN_ALARM;
    ledMask = pin << LED_SHIFT;
    ledStat = ledMask;
    alarm_set_leds(ledStat);
    keyDelay();                 // ожидаем затухания дребезга контактов

    snd = alarm_getsound(pin, fname);
    wav_open((char *) fname);
    alarmLedTicks = int1TickPerSec >> 1;
    timer_inscnt(&minTicks);    // добавляем счетчик таймера проигрывания

    alarm_redraw(pin);
    wav_startplay();

    // начинаем проигрывание не менее MIN_ALARM секунд
    minTicks = 0;
    while (pin || minTicks < maxTicks)
    {
        npin = alarm_check();
        // проверяем состояние пинов тревожки
        if (npin != pin)
        {
            // состояние тревожных входов изменилось
            // корректируем светодиоды
            ledMask = npin << LED_SHIFT;
            ledStat &= ledMask;
            alarm_set_leds(ledStat);
            // проверяем, не нужно ли менять звук тревожки
            if (npin)
            {
                nsnd = alarm_getsound(npin, fname);
                if (nsnd != snd)
                {
                    // меняем сирену
                    wav_stopplay();
                    wav_open((char *) fname);
                    wav_startplay();
                    snd = nsnd;
                }
                // состояние пинов тревожки изменилось
                alarm_redraw(npin);
            }
        }

        if (!wav_proceed())
        {
            // доиграли канал до конца, пора определяться дальше
            wav_stopplay();
            if (npin)
            {
                // еще остались каналы
//                snd = alarm_getsound(npin, fname);
                wav_open((char *) fname);
                wav_startplay();
            }
        }

        if (int1Ticks >= int1TickPerSec)
        {
            invertScreen(alarmFrame);
            alarmFrame ^= 1;
            int1Ticks = 0;
            alarmLedTicks = int1TickPerSec >> 1;
            ledStat = (ledStat ^ LED_MASK) & ledMask;
            alarm_set_leds(ledStat);
        } else {
            if (int1Ticks >= alarmLedTicks)
            {
                alarmLedTicks = int1TickPerSec;
                ledStat = (ledStat ^ LED_MASK) & ledMask;
                alarm_set_leds(ledStat);
            }
        }
        pin = npin;
    } // while
    invertScreen(0);
    if (wav_proceed())
        wav_stopplay();
    alarm_set_leds(0);
    DAC_POWER_OFF();
    timer_dellast();
    alarm_init();
}

