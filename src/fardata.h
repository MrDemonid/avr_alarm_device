#pragma once

/*****************************************************************************
 Названия месяцев для календаря
 *****************************************************************************/


/*****************************************************************************
 ID пунктов меню
 *****************************************************************************/

#define MMENU_EXIT              0xFF
#define MMENU_CANCEL            0xFE


//  main menu
#define MMENU_DALLAS            0x01
#define MMENU_SOUNDS            0x02
#define MMENU_VOLUMES           0x03
#define MMENU_DATE              0x04
#define MMENU_TIME              0x05
#define MMENU_COLORS            0x06
#define MMENU_RADIO             0x07
#define MMENU_FIRSTITEM         MMENU_DALLAS


//  Dallas
#define DMENU_DEV1              0x01
#define DMENU_DEV2              0x02
#define DMENU_DEV3              0x03
#define DMENU_DEV4              0x04


//  Время
#define TMENU_SET               0x01    // установка времени
#define TMENU_ADJ               0x02    // установка корректировки
#define TMENU_FIRSTITEM         TMENU_SET


//  Звук тревоги: тип сигнала
#define SMENU_CASH              0x01
#define SMENU_CHECKPNT          0x02
#define SMENU_STORAGE           0x03
#define SMENU_FIRSTITEM         SMENU_CASH


//  Звук тревоги: выбор и тестирование файла
#define FMENU_FILE              0x01
#define FMENU_PLAY              0x02


//  Радио
#define RADMENU_BASSBOOST       0x01
#define RADMENU_SOFTMUTE        0x02
#define RADMENU_RSTCHAN         0x03
#define RADMENU_FIRSTITEM       RADMENU_BASSBOOST

#define SWMENU_ON               0x01
#define SWMENU_OFF              0x02
#define SWMENU_FIRSTITEM        SWMENU_ON


//  Цвета
#define COLMNU_DALLAS           0x01
#define COLMNU_CALEND           0x02
#define COLMNU_PRESSURE         0x03
#define COLMNU_RADIO            0x04
#define COLMNU_CLOCK            0x05
#define COLMNU_FIRSTITEM        COLMNU_DALLAS


//  Температура (цвета)
#define DLSMNU_BACKGR           0x01
#define DLSMNU_TEXT             0x02
#define DLSMNU_FIRSTITEM        DLSMNU_BACKGR


//  Календарь (цвета)
#define DTMNU_BACKGR            0x01    // общий цвет фона
#define DTMNU_MIDWEEK           0x02    // цвет текста будних дней
#define DTMNU_WEEKEND           0x03    // цвет текста выходных дней
#define DTMNU_BKGREVEN          0x04    // цвет фона четных столбцов
#define DTMNU_BKGRODD           0x05    // цвет фона нечетных столбцов
#define DTMNU_BKGRWEEK          0x06    // цвет фона названий дней недели
#define DTMNU_BKGRCUR           0x07    // цвет фона текущего дня
#define DTMNU_FIRSTITEM         DTMNU_BACKGR


//  Барометр (цвета)
#define PRSMNU_BACKGR           0x01    // цвет фона
#define PRSMNU_TEXTCOL          0x02    // цвет цифр
#define PRSMNU_FIRSTITEM        PRSMNU_BACKGR


//  Радио (цвета)
#define RDCMNU_BACKGR           0x01    // общий цвет фона
#define RDCMNU_FREQCOL          0x02    // цвет частоты
#define RDCMNU_VOLUMECOL        0x03    // цвет бара громкости
#define RDCMNU_VOLDARKCOL       0x04    // цвет бара громкости (оставшегося до полного)
#define RDCMNU_STRENGTHCOL      0x05    // цвет уровня сигнала
#define RDCMNU_STATUSCOL        0x06    // цвет строки состояния
#define RDCMNU_FIRSTITEM        RDCMNU_BACKGR


//  Часы (цвета)
#define CLMNU_BACKGR            0x01
#define CLMNU_BKGRBORD          0x02    // цвет фона бордюра часиков
#define CLMNU_BKGRFACE          0x03    // цвет фона часиков
#define CLMNU_ARROWSEC          0x04    // цвет секундной стрелки
#define CLMNU_ARROW             0x05    // цвет минутной и часовой стрелки
#define CLMNU_HOURLABEL         0x06    // цвет часовых меток
#define CLMNU_MINLABEL          0x07    // цвет минутных меток
#define CLMNU_FIRSTITEM         CLMNU_BACKGR

