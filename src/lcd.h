#pragma once

#include <avr/io.h>
#include <avr/pgmspace.h>

#include <stdint.h>
#include <stdbool.h>

#define __144_BLACK_PCB__


/*
  Порты управления дисплеем
  */
#define CONTROLLER_SS_PORT      PORTB       // SPI_SS - PB0
#define CONTROLLER_SS_PIN       0           // не нужен, но должен быть настроен на выход

#define CONTROLLER_MOSI_PORT    PORTB       // SPI_MOSI - PB2
#define CONTROLLER_MOSI_PIN         2

#define CONTROLLER_SCK_PORT     PORTB       // SPI_SCK - PB1
#define CONTROLLER_SCK_PIN      1

#define CONTROLLER_CS_PORT      PORTB       // CS - PB7
#define CONTROLLER_CS_PIN       7

#define CONTROLLER_RST_PORT     PORTB       // RESET - PB4
#define CONTROLLER_RST_PIN      4

#define CONTROLLER_DC_PORT      PORTB       // линия A0 - выбор регистра данных/команд - PB5
#define CONTROLLER_DC_PIN       5

#define CONTROLLER_HL_PORT      PORTB       // подсветка дисплея - PB6
#define CONTROLLER_HL_PIN       6


#define DEFAULT_DISPLAY_CONTRAST        65
#define DEFAULT_HIGHLIGHT_TIME          0xffff
#define DEFAULT_HIGHLIGHT_LEVEL_HIGH    0xff
#define DEFAULT_HIGHLIGHT_LEVEL_LOW     0

// смещение координат (может быть разным у разных дисплеев)
#define LCD_DELTA_X                     2
#define LCD_DELTA_Y                     1


// Color definitions
#define COLOR_BLACK             0x0000
#define COLOR_BLUE              0x0014
#define COLOR_GREEN             0x0540
#define COLOR_CYAN              0x0554
#define COLOR_RED               0xA000
#define COLOR_MAGENTA           0xA014
#define COLOR_BROWN             0xA2A0
#define COLOR_GRAY              0xA554
#define COLOR_DARKGRAY          0x52AA
#define COLOR_LIGHTBLUE         0x52BF
#define COLOR_LIGHTGREEN        0x57EA
#define COLOR_LIGHTCYAN         0x57FF
#define COLOR_LIGHTRED          0xFAAA
#define COLOR_LIGHTMAGENTA      0xFABF
#define COLOR_YELLOW            0xFFEA
#define COLOR_WHITE             0xFFFF


void lcd_init(void);

void setScrollArea(uint16_t tfa, uint16_t bfa);

void invertScreen(bool f);

void fillScreen(uint16_t color);
void fillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t color);
void drawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t color);
void drawPixel(uint8_t x, uint8_t y, uint16_t color);

void drawBitmap(uint8_t x, uint8_t y, uint_farptr_t bmp, uint16_t color, uint16_t bkgr);

uint16_t rgb2col(uint8_t r, uint8_t g, uint8_t b);
void col2rgb(uint16_t col, uint8_t *r, uint8_t *g, uint8_t *b);

void drawBigPixel(uint8_t x, uint8_t y, uint16_t color, uint16_t bkgr);

void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
void drawVerticalLine(uint8_t x, uint8_t y, uint8_t h, uint16_t color);
void drawHorizontalLine(uint8_t x, uint8_t y, uint8_t w, uint16_t color);
void fillCircle(uint8_t x0, uint8_t y0, uint8_t r, uint16_t color);


void drawDataStart(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
void drawDataFinish(void);
void drawDataNext(uint8_t hi, uint8_t lo);
void drawDataNextW(uint16_t d);


#if defined(__144_RED_PCB__)
    #define LCD_WIDTH       128     //the REAL W resolution of the TFT
    #define LCD_HEIGHT      128     //the REAL H resolution of the TFT
    #define _GRAMWIDTH      128
    #define _GRAMHEIGH      160     //160
    #define _GRAMSIZE       _GRAMWIDTH * _GRAMHEIGH     //*see note 1
    #define __COLORSPC      1       // 1:GBR - 0:RGB
    #define __GAMMASET3             //uncomment for another gamma
    #define __OFFSET        32                          //*see note 2
#elif defined (__144_BLACK_PCB__)
    #define LCD_WIDTH       128     //the REAL W resolution of the TFT
    #define LCD_HEIGHT      128     //the REAL H resolution of the TFT
    #define _GRAMWIDTH      128
    #define _GRAMHEIGH      128
    #define _GRAMSIZE       _GRAMWIDTH * _GRAMHEIGH//*see note 1
    #define __COLORSPC      1       // 1:GBR - 0:RGB
    #define __GAMMASET1             //uncomment for another gamma
    #define __OFFSET        0
#elif defined (__22_RED_PCB__)
    #define LCD_WIDTH       240     //the REAL W resolution of the TFT
    #define LCD_HEIGHT      320     //the REAL H resolution of the TFT
    #define _GRAMWIDTH      240
    #define _GRAMHEIGH      320
    #define _GRAMSIZE       _GRAMWIDTH * _GRAMHEIGH
    #define __COLORSPC      1       // 1:GBR - 0:RGB
    #define __GAMMASET1             //uncomment for another gamma
    #define __OFFSET        0
#else
    #define LCD_WIDTH       128     //128
    #define LCD_HEIGHT      160     //160
    #define _GRAMWIDTH      128
    #define _GRAMHEIGH      160
    #define _GRAMSIZE       _GRAMWIDTH * _GRAMHEIGH
    #define __COLORSPC      1       // 1:GBR - 0:RGB
    #define __GAMMASET1
    #define __OFFSET        0
#endif
