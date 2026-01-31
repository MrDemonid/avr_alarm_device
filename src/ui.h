#pragma once

#include <avr/io.h>
#include <stdio.h>
#include <stdlib.h>

#include "fonts.h"
#include "lcd.h"


// цвета для отрисовки
#define BRW_COLTEXT             COLOR_WHITE
#define BRW_COLBKGR             COLOR_BLUE
#define BRW_SELTEXT             COLOR_YELLOW
#define BRW_SELBKGR             COLOR_RED


void init_ui(void);

bool uiBrowser(uint8_t fname[]);
