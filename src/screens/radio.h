#pragma once


extern uint16_t radBackGr;              // цвет фона радио
extern uint16_t radFreqCol;             // цвет частоты
extern uint16_t radVolCol;              // цвет бара громкости
extern uint16_t radVolColDark;          // цвет бара громкости (оставшегося до полного)
extern uint16_t radStrengthCol;         // цвет полоски уровня сигнала
extern uint16_t radStatusCol;           // цвет строки подсказки


/*
  инициализация модуля радио
*/
bool radio_init(void);

/*
  начало работы модуля
*/
void radio_start(uint8_t x, uint8_t y, uint8_t w, uint8_t h);

/*
  функция этапа выполнения
*/
void radio_update(uint8_t key);

/*
  остановка работы модуля
*/
void radio_stop(void);

/*
  приостановка работы модуля без выключения усилителя
*/
void radio_pause(void);

/*
  функция предпросмотра для настройки цветов
*/
void radio_view(void);


void radio_clearChan(void);
