#pragma once

// входы сигналки
#define PIN_CASH        0
#define PIN_CHECKPNT    1
#define PIN_STORAGE     2

// выходы светодиодов
#define LED_CASH        4
#define LED_CHECKPNT    5
#define LED_STORAGE     6

#define LED_MASK        (_BV(LED_CASH)|_BV(LED_CHECKPNT)|_BV(LED_STORAGE))
#define LED_SHIFT       4

#define ALARM_INPUT_MASK (_BV(PIN_CASH)|_BV(PIN_CHECKPNT)|_BV(PIN_STORAGE))


// минимальное время проигрывания сигнала тревоги
#define MIN_ALARM       2               // 2 секунды


void alarm_init(void);
uint8_t alarm_check(void);

void alarm_run(uint8_t pin);
