#pragma once


#define MENU_SCRBKGR   COLOR_BLUE       // цвет фона экрана
#define MENU_TITLETEXT COLOR_YELLOW     // цвет текста заголовка окна меню
#define MENU_TITLEBKGR COLOR_LIGHTBLUE  // цвет фона заголовка окна меню

#define MENU_BACKGR    COLOR_DARKGRAY   // цвет фона меню
#define MENU_STRING    COLOR_WHITE      // цвет текста меню
#define MENU_SELCOL    COLOR_BLACK      // цвет выделенного текста
#define MENU_SELBKGR   COLOR_MAGENTA    // цвет фона выделенного меню

#define MENU_NUMBER    COLOR_BLACK      // цвет текста меню дат и времени
#define MENU_NUMBKGR   COLOR_GREEN      // цвет фона цифр меню дат и времени
#define MENU_NUMSEL    COLOR_WHITE      // цвет фона цифр меню текущих дат и времени

// цвет регулировки громкости
#define MENU_VOLFREE   COLOR_BLACK      //
#define MENU_VOLUSED   COLOR_WHITE

// цвета регулировки цветов
#define MENU_COLORNORM  COLOR_WHITE
#define MENU_COLORFREE  COLOR_BLACK
#define MENU_COLORSEL   COLOR_RED
#define MENU_COLORFSEL  COLOR_DARKGRAY


/*
  глобальные переменные настроек
*/


void do_setup(void);

void eeprom_read_string(uint8_t *offset, uint8_t *buff);
void eeprom_write_string(uint8_t *offset, uint8_t *buff);
