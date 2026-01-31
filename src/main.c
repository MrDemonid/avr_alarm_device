#include "config.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdbool.h>

#include "lcd.h"
#include "text.h"
#include "keyb.h"
#include "settings.h"
#include "timers.h"

#include "hardware/pcf8583.h"

#include "screens/calend.h"
#include "screens/pressure.h"
#include "screens/dallas.h"
#include "screens/radio.h"
#include "screens/clock.h"

#include "alarms.h"
#include "ui.h"
#include "wav.h"

#include "lstdio.h"

#include "version.h"



/*============================================================================

                                VARIABLES

==============================================================================*/
const char szOk[] PROGMEM = {"ok\n"};
const char szBad[] PROGMEM = {"bad\n"};



static char dscreen;


void init_screens(bool dallas)
{
    if (dallas)
        dallas_start(0, 0, 128, 53);
    switch (dscreen)
    {
        case 0: radio_stop();
                calend_start(0, 53, 128, 128-53);
                break;
        case 1: clock_start(0,53,128,128-53);
                break;
        case 2: radio_start(0,53,128,128-53);
                break;
    }

}


int main(void)
{
//    bool run;
    uint8_t ch;

    XMCRB = 0x07;               // XMM = 111b - отключили внешнюю память
    MCUCR &= ~_BV(SRE);         // disable external memory

    // инициализируем CS для SD-карты, чтобы не глючила её инициализация
    DDRD |= _BV(7);
    PORTD |= _BV(7);

    // инициализируем дисплей
    lcd_init();
    ttyInit();
    sei();
/*
    eeprom_write_word(RADIO_BACKGR, COLOR_BLUE);
    eeprom_write_word(RADIO_FREQCOL, COLOR_YELLOW);
    eeprom_write_word(RADIO_VOLUMECOL, COLOR_WHITE);
    eeprom_write_word(RADIO_VOLDARK, COLOR_DARKGRAY);
    eeprom_write_word(RADIO_STATUSCOL, COLOR_WHITE);
    eeprom_write_word(RADIO_STRENGTH, COLOR_BLACK);
    eeprom_write_word(CLOCK_DGTEXT, COLOR_WHITE);
*/

    lxputs(pgm_get_far_address(szVersion));

    // инициализируем периферию
    timer_init();               // инициализируем таймер на 60 Гц
    keyInit();                  // инициализируем клавиатуру
    alarm_init();               // инициализируем систему тревожки
    init_ui();                  // инициализируем SD-карту
    init_wav();                 // инициализируем covox

    dallas_init();
    calend_init();
    clock_init();
    pressure_init();
    radio_init();

    time_init();                // инициализируем корректировку времени

    // небольшая пауза
    _delay_ms(4000);
    dscreen = 0;
    init_screens(1);

    sei();

    while (1)
    {
        uint8_t pin_alr = alarm_check();
        if (pin_alr)
        {
            if (dscreen == 2)
                radio_pause();
            alarm_run(pin_alr);
            init_screens(1);
        }
        dallas_update(0);
        ch = keyHit();
        if (ch == KEY_ENTER)
        {
            switch (keyGet())
            {
                case KEY_ENTER:
                    dscreen++;
                    if (dscreen > 2)
                        dscreen = 0;
                    init_screens(0);
                    break;
                case KEY_LENTER:
                    if (dscreen == 2)
                        radio_stop();
                    do_setup();
                    init_screens(1);
            }
            while (keyHit());
        } else {
            switch (dscreen)
            {
                case 0: calend_update(0);
                        break;
                case 1: clock_update(0);
                        break;
                case 2: radio_update(ch);
                        break;
            }
        }

        // корректируем часики
        time_check();
    } // while
}

