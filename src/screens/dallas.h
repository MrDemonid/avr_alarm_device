#pragma once


#define DALLAS_CONVERT  (13*TIMER_SEC)  // время (в тиках таймера) обновления показаний датчика
#define DALLAS_REFRESH  (15*TIMER_SEC)  // время (в тиках таймера) обновления показаний датчика


extern uint16_t dlcText;        // цвет текста
extern uint16_t dlcBackGr;      // цвет фона


/*
  инициализация модуля
*/
bool dallas_init(void);

/*
  начало работы модуля
*/
void dallas_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h);

/*
  функция этапа выполнения
*/
void dallas_update(uint8_t key);

/*
  остановка работы модуля
*/
//void dallas_stop(void);

/*
  функция предпросмотра для настройки цветов
*/
void dallas_view(void);
