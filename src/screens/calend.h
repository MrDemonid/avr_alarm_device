#pragma once


extern uint16_t dtcBackGr;     // общий цвет фона
extern uint16_t dtcMidWeek;    // цвет текста будних дней
extern uint16_t dtcWeekEnd;    // цвет текста выходных дней
extern uint16_t dtcEvenBkGr;   // цвет фона четных столбцов
extern uint16_t dtcOddBkGr;    // цвет фона нечетных столбцов
extern uint16_t dtcWeekBkGr;   // цвет фона названий дней недели
extern uint16_t dtcCurBkGr;    // цвет фона текущего дня



/*
  инициализация модуля календаря
*/
bool calend_init(void);

/*
  начало работы модуля
*/
void calend_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h);

/*
  функция этапа выполнения
*/
void calend_update(uint8_t key);

/*
  остановка работы модуля
*/
//void calend_stop(void);

/*
  функция предпросмотра для настройки цветов
*/
void calend_view(void);
