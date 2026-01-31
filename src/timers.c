#include "config.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>

#include "timers.h"
#include "lstdio.h"


static volatile uint8_t  timerNum;      // количество счетчиков
static volatile uint16_t *timerCnt[10]; // сами счетчики


void timer_inscnt(uint16_t *count)
{
    timerCnt[timerNum] = count;
    timerNum++;
}

void timer_dellast(void)
{
    if (timerNum)
        timerNum--;
}

uint16_t timer_getspd(void)
{
    return F_CPU/1024/255;
}

// натсройка таймера 2 на отсчет, с частотой 61-76 Hz
void timer_init(void)
{
    timerNum = 0;

    TCCR2 |= _BV(CS22)|_BV(CS20); // делитель на 1024
    OCR2  = 0x00;
    TCNT2 = 1;                    // доп делитель 255: fr = 61-76 Hz
    TIMSK |= _BV(TOIE2);
    lxprintf(FSTR("timer: %uHz\n"),timer_getspd());
}

ISR(TIMER2_OVF_vect)
{
    uint8_t i;

    TCNT2 = 1;
    for (i = 0; i < timerNum; i++)
        (*timerCnt[i])++;
}

