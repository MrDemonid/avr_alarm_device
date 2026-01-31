#pragma once
#include "config.h"


#define TIMER_SEC               (F_CPU/1024/255)

/*
  инициализация таймера 2 на отсчет, с частотой 61-76 Hz
*/
void timer_init(void);

/*
  добавление адреса счетчика для таймера
*/
void timer_inscnt(uint16_t *count);
/*
  удаление последнего счетчика
*/
void timer_dellast(void);

/*
  возвращает частоту таймера в герцах
*/
uint16_t timer_getspd(void);
