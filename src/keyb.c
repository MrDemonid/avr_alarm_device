#include "config.h"
#include <avr/io.h>
#include <util/delay.h>

#include "keyb.h"


void keyDelay(void) { _delay_ms(KEY_DELAY); }


void keyInit(void)
{
    DDRA &= ~(_BV(KEY_PIN_UP) | _BV(KEY_PIN_DOWN) | _BV(KEY_PIN_LEFT) | _BV(KEY_PIN_RIGHT) | _BV(KEY_PIN_ENTER));
    // pull up enable
    PORTA |= _BV(KEY_PIN_UP) | _BV(KEY_PIN_DOWN) | _BV(KEY_PIN_LEFT) | _BV(KEY_PIN_RIGHT) | _BV(KEY_PIN_ENTER);
}


char keyWait(uint8_t nKey, uint8_t lKey)
{
    uint8_t n;

    n = 0;
    while (keyHit()) // delay(30ms)
    {
        n++;
        if (n > (1000 / KEY_DELAY))
            return lKey;
    }
    return nKey;
}

char keyGet(void)
{
    while (!keyHit())
        ;
    if (keyUp())
    {
        return keyWait(KEY_UP, KEY_LUP);
    }
    if (keyDown())
    {
        return keyWait(KEY_DOWN, KEY_LDOWN);
    }
    if (keyLeft())
    {
        return keyWait(KEY_LEFT, KEY_LLEFT);
    }
    if (keyRight())
    {
        return keyWait(KEY_RIGHT, KEY_LRIGHT);
    }
    if (keyEnter())
    {
        return keyWait(KEY_ENTER, KEY_LENTER);
    }
    return 0;
}


char keyHit(void)
{
    char ch;

    ch = 0;
    if (keyUp())
    {
        ch = KEY_UP;
    }
    else if (keyDown())
    {
        ch = KEY_DOWN;
    }
    else if (keyLeft())
    {
        ch = KEY_LEFT;
    }
    else if (keyRight())
    {
        ch = KEY_RIGHT;
    }
    else if (keyEnter())
    {
        ch = KEY_ENTER; // просто нажатие ENTER
    }
    if (ch)
        keyDelay();
    return ch;
}
