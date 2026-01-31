#pragma once

extern uint16_t clcBackGr;
extern uint16_t clcBordBkGr;   // цвет фона бордюра часиков
extern uint16_t clcFaceBkGr;   // цвет фона часиков
extern uint16_t clcArrowSec;   // цвет секундной стрелки
extern uint16_t clcArrow;      // цвет минутной и часовой стрелки
extern uint16_t clcHourLabel;  // цвет часовых меток
extern uint16_t clcMinLabel;   // цвет минутных меток


/*
  инициализация модуля радио
*/
bool clock_init(void);

/*
  начало работы модуля
*/
void clock_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h);

/*
  функция этапа выполнения
*/
void clock_update(uint8_t key);

/*
  остановка работы модуля
*/
//void clock_stop(void);

/*
  функция предпросмотра для настройки цветов
*/
void clock_view(void);
