// Menu definitions
// 864 bytes

.nolist
#include <avr/io.h>     // Include device specific definitions.
#include "fardata.h"
.list


.global mainmenu
.global dallasmenu
.global timemenu
.global sndtmenu
.global sndfmenu
.global radiomenu
.global onoffmenu
.global colormenu
.global temprmenu
.global calendmenu
.global pressuremenu
.global radcolmenu
.global clockmenu



;------------------------------------------------------------------------------
; MACROS
;------------------------------------------------------------------------------
.macro SETSTR lab, val
\lab\() :   .asciz "\val"
        .align 2
.endm

.macro SUBMENU id, val
        .byte \id
        .long \val
.endm



;------------------------------------------------------------------------------
; CODE
;------------------------------------------------------------------------------

.section .text


;=============================================================================
;=============================================================================
;================================ Calendar ===================================
;=============================================================================
;=============================================================================



SETSTR mon1, "Январь"
SETSTR mon2, "Февраль"
SETSTR mon3, "Март"
SETSTR mon4, "Апрель"
SETSTR mon5, "Май"
SETSTR mon6, "Июнь"
SETSTR mon7, "Июль"
SETSTR mon8, "Август"
SETSTR mon9, "Сентябрь"
SETSTR mon10, "Октябрь"
SETSTR mon11, "Ноябрь"
SETSTR mon12, "Декабрь"

.global monthnames
monthnames:
        .long mon1
        .long mon2
        .long mon3
        .long mon4
        .long mon5
        .long mon6
        .long mon7
        .long mon8
        .long mon9
        .long mon10
        .long mon11
        .long mon12
        .align 2



;=============================================================================
;=============================================================================
;=============================== Settings menu ===============================
;=============================================================================
;=============================================================================

SETSTR szmExit, "Выход"
SETSTR szmCancel, "Отмена"



;------------------------------------------------------------------------------
; Main menu
;------------------------------------------------------------------------------
;
SETSTR szmm0, "Датчик темп."
SETSTR szmm1, "Звук тревоги"
SETSTR szmm2, "Громкость"
SETSTR szmm3, "Дата"
SETSTR szmm4, "Время"
SETSTR szmm5, "Цвета"
SETSTR szmm6, "Радио"


mainmenu:
        SUBMENU MMENU_DALLAS, szmm0
        SUBMENU MMENU_SOUNDS, szmm1
        SUBMENU MMENU_VOLUMES, szmm2
        SUBMENU MMENU_DATE, szmm3
        SUBMENU MMENU_TIME, szmm4
        SUBMENU MMENU_COLORS, szmm5
        SUBMENU MMENU_RADIO, szmm6
        SUBMENU MMENU_EXIT, szmExit
        .align 2

;------------------------------------------------------------------------------
; Dallas menu
;------------------------------------------------------------------------------
SETSTR szmd0, "Датчик 1"
SETSTR szmd1, "Датчик 2"
SETSTR szmd2, "Датчик 3"
SETSTR szmd3, "Датчик 4"

dallasmenu:
        SUBMENU DMENU_DEV1, szmd0
        SUBMENU DMENU_DEV2, szmd1
        SUBMENU DMENU_DEV3, szmd2
        SUBMENU DMENU_DEV4, szmd3
        SUBMENU MMENU_EXIT, szmExit
        .align 2



;------------------------------------------------------------------------------
; Time menu
;------------------------------------------------------------------------------
SETSTR sztm0, "Время"
SETSTR sztm1, "Корректировка"

timemenu:
        SUBMENU TMENU_SET, sztm0
        SUBMENU TMENU_ADJ, sztm1
        SUBMENU MMENU_EXIT, szmExit
        .align 2



;------------------------------------------------------------------------------
; Alarms sound menu
;------------------------------------------------------------------------------
SETSTR szsf0, "Касса"
SETSTR szsf1, "Пост"
SETSTR szsf2, "Магазин"

sndtmenu:
        SUBMENU SMENU_CASH, szsf0
        SUBMENU SMENU_CHECKPNT, szsf1
        SUBMENU SMENU_STORAGE, szsf2
        SUBMENU MMENU_EXIT, szmExit
        .align 2



;------------------------------------------------------------------------------
; File menu
;------------------------------------------------------------------------------
SETSTR szmf0, "Файл"
SETSTR szmf1, "Тест"

sndfmenu:
        SUBMENU FMENU_FILE, szmf0
        SUBMENU FMENU_PLAY, szmf1
        SUBMENU MMENU_CANCEL, szmCancel
        SUBMENU MMENU_EXIT, szmExit
        .align 2


;------------------------------------------------------------------------------
; Radio menu
;------------------------------------------------------------------------------
SETSTR szrd0, "Bass boost"
SETSTR szrd1, "Soft mute"
SETSTR szrd2, "Сброс каналов"

radiomenu:
        SUBMENU RADMENU_BASSBOOST, szrd0
        SUBMENU RADMENU_SOFTMUTE, szrd1
        SUBMENU RADMENU_RSTCHAN, szrd2
        SUBMENU MMENU_EXIT, szmExit
        .align 2



SETSTR szon, "Вкл."
SETSTR szoff, "Выкл."

onoffmenu:
        SUBMENU SWMENU_ON, szon
        SUBMENU SWMENU_OFF, szoff
        SUBMENU MMENU_EXIT, szmExit
        .align 2


;------------------------------------------------------------------------------
; Colors menu
;------------------------------------------------------------------------------
SETSTR szcol0, "Температура"
SETSTR szcol1, "Календарь"
SETSTR szcol2, "Барометр"
SETSTR szcol3, "Радио"
SETSTR szcol4, "Часы"

colormenu:
        SUBMENU COLMNU_DALLAS, szcol0
        SUBMENU COLMNU_CALEND, szcol1
        SUBMENU COLMNU_PRESSURE, szcol2
        SUBMENU COLMNU_RADIO, szcol3
        SUBMENU COLMNU_CLOCK, szcol4
        SUBMENU MMENU_EXIT, szmExit
        .align 2



;------------------------------------------------------------------------------
; Temperature color menu
;------------------------------------------------------------------------------
SETSTR szbackgr, "Фон"
SETSTR szforegr, "Текст"

temprmenu:
        SUBMENU DLSMNU_BACKGR, szbackgr
        SUBMENU DLSMNU_TEXT, szforegr
        SUBMENU MMENU_EXIT, szmExit
        .align 2



;------------------------------------------------------------------------------
; Calendar color menu
;------------------------------------------------------------------------------
SETSTR szdt1, "Будние дни"
SETSTR szdt2, "Выходные дни"
SETSTR szdt3, "Чет. столбцы"
SETSTR szdt4, "Нечет. столбцы"
SETSTR szdt5, "Дни недели"
SETSTR szdt6, "Текущий день"

calendmenu:
        SUBMENU DTMNU_BACKGR, szbackgr
        SUBMENU DTMNU_MIDWEEK, szdt1
        SUBMENU DTMNU_WEEKEND, szdt2
        SUBMENU DTMNU_BKGREVEN, szdt3
        SUBMENU DTMNU_BKGRODD, szdt4
        SUBMENU DTMNU_BKGRWEEK, szdt5
        SUBMENU DTMNU_BKGRCUR, szdt6
        SUBMENU MMENU_EXIT, szmExit
        .align 2



;------------------------------------------------------------------------------
; Barometer color menu
;------------------------------------------------------------------------------
pressuremenu:
        SUBMENU PRSMNU_BACKGR, szbackgr
        SUBMENU PRSMNU_TEXTCOL, szforegr
        SUBMENU MMENU_EXIT, szmExit
        .align 2



;------------------------------------------------------------------------------
; Radio color menu
;------------------------------------------------------------------------------
SETSTR szrad2, "Частота"
SETSTR szrad3, "Громкость"
SETSTR szrad4, "Громкость ост"
SETSTR szrad5, "Мощь сигнала"
SETSTR szrad6, "Строка помощи"

radcolmenu:
        SUBMENU RDCMNU_BACKGR, szbackgr
        SUBMENU RDCMNU_FREQCOL, szrad2
        SUBMENU RDCMNU_VOLUMECOL, szrad3
        SUBMENU RDCMNU_VOLDARKCOL, szrad4
        SUBMENU RDCMNU_STRENGTHCOL, szrad5
        SUBMENU RDCMNU_STATUSCOL, szrad6
        SUBMENU MMENU_EXIT, szmExit
        .align 2



;------------------------------------------------------------------------------
; Clock color menu
;------------------------------------------------------------------------------
SETSTR szcl1, "Окаемка"
SETSTR szcl2, "Циферблат"
SETSTR szcl3, "Сек. стрелка"
SETSTR szcl4, "Час. стрелка"
SETSTR szcl5, "Часовые метки"
SETSTR szcl6, "Минутные метки"

clockmenu:
        SUBMENU CLMNU_BACKGR, szbackgr
        SUBMENU CLMNU_BKGRBORD, szcl1
        SUBMENU CLMNU_BKGRFACE, szcl2
        SUBMENU CLMNU_ARROWSEC, szcl3
        SUBMENU CLMNU_ARROW, szcl4
        SUBMENU CLMNU_HOURLABEL, szcl5
        SUBMENU CLMNU_MINLABEL, szcl6
        SUBMENU MMENU_EXIT, szmExit
        .align 2




