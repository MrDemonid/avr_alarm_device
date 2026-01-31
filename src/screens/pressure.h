#pragma once


#define PRESSURE_REFRESH    (15*TIMER_SEC) // время обновления данных (в тиках таймера)


extern uint16_t prsBackGr;      // цвет фона
extern uint16_t prsForeGr;      // цвет текста


/*
  инициализация модуля барометра
*/
bool pressure_init(void);

/*
  начало работы модуля
*/
void pressure_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h);

/*
  функция этапа выполнения
*/
void pressure_update(void);

/*
  функция предпросмотра для настройки цветов
*/
void pressure_view(void);

/*
  возвращает необходимую модулю высоту экрана
*/
uint8_t pressure_needHeight(void);
