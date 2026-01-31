#pragma once

#define F_CPU 16000000UL
// #define F_CPU 20000000UL

#define sbi(var, mask)   ((var) |= _BV(mask))
#define cbi(var, mask)   ((var) &= ~(_BV(mask)))
#define DDR(x) (*(&x - 1))
#define PIN(x) (*(&x - 2))

// адреса в EEPROM переменных

#define BASE_YEAR_OFFSET        (uint16_t *) 0  // год div 4
#define CUR_YEAR_OFFSET         (uint8_t *) 2   // год mod 4
#define CUR_MONTH_OFFSET        (uint8_t *) 3   // месяц
#define CUR_DAY_OFFSET          (uint8_t *) 4   // день

#define ADJUST_SEC              (uint8_t *) 5   // корректировка времени (сек)
#define ADJUST_HSEC             (uint8_t *) 6   // корректировка времени (1/100 сек)

#define BASE_DATE_RESERV        (uint8_t *) 7   // резерв 3 байта
#define VOLUME_OFFSET           (uint8_t *) 10
#define DALLAS_OFFSET           (uint8_t *) 11
// цвета
#define DALLAS_COLOR            (uint16_t *) 12
#define DALLAS_BACKGR           (DALLAS_COLOR + 2)
// цвета календаря
#define DATE_BACKGR             (DALLAS_BACKGR + 2) // общий цвет фона
#define DATE_MIDWEEK            (DATE_BACKGR + 2)   // цвет текста будних дней
#define DATE_WEEKEND            (DATE_MIDWEEK + 2)  // цвет текста выходных дней
#define DATE_BKGREVEN           (DATE_WEEKEND + 2)  // цвет фона четных столбцов
#define DATE_BKGRODD            (DATE_BKGREVEN + 2) // цвет фона нечетных столбцов
#define DATE_BKGRWEEK           (DATE_BKGRODD + 2)  // цвет фона названий дней недели
#define DATE_BKGRCUR            (DATE_BKGRWEEK + 2) // цвет фона текущего дня
// цвета часиков
#define CLOCK_BACKGR            (DATE_BKGRCUR + 2)
#define CLOCK_BKGRBORD          (CLOCK_BACKGR + 2)  // цвет фона бордюра часиков
#define CLOCK_BKGRFACE          (CLOCK_BKGRBORD+2)  // цвет фона часиков
#define CLOCK_ARROWSEC          (CLOCK_BKGRFACE+2)  // цвет секундной стрелки
#define CLOCK_ARROW             (CLOCK_ARROWSEC+2)  // цвет минутной и часовой стрелки
#define CLOCK_HOURLABEL         (CLOCK_ARROW+2)     // цвет часовых меток
#define CLOCK_MINLABEL          (CLOCK_HOURLABEL+2) // цвет минутных меток
#define CLOCK_DGTEXT            (CLOCK_MINLABEL+2)  // цвет текста цифровых данных

// цвета радио
#define RADIO_BACKGR            (CLOCK_DGTEXT+8)    // общий цвет фона
#define RADIO_FREQCOL           (RADIO_BACKGR+2)    // цвет частоты
#define RADIO_VOLUMECOL         (RADIO_FREQCOL+2)   // цвет бара громкости
#define RADIO_VOLDARK           (RADIO_VOLUMECOL+2) // цвет бара громкости (оставшегося до полного)
#define RADIO_STRENGTH          (RADIO_VOLDARK+2)   // цвет полоски уровня сигнала
#define RADIO_STATUSCOL         (RADIO_STRENGTH+2)  // цвет строки состояния
#define RADIO_VOLUME            (uint8_t *)(RADIO_STATUSCOL+2) // уровень громкости
#define RADIO_BASSBOOST         (RADIO_VOLUME+1)
#define RADIO_SOFTMUTE          (RADIO_BASSBOOST+1)
// цвета барометра
#define PRESSURE_BACKGR         (uint16_t *)(RADIO_SOFTMUTE+8)  // цвет фона
#define PRESSURE_TEXTCOL        (PRESSURE_BACKGR+2) // цвет текста


#define RADIO_FREQSCNT          (uint8_t *)(2*1024) // количество предопределенных каналов радио
#define RADIO_FREQSCUR          (uint8_t *)(RADIO_FREQSCNT+1) // текущий канал
#define RADIO_FREQS             (uint16_t *)(RADIO_FREQSCUR+1)// список предопределенных каналов радио

#define SOUND_CHECKPNT          (uint8_t *) (3*1024)// последний Кб
#define SOUND_CASH              (SOUND_CHECKPNT+300)
#define SOUND_STORAGE           (SOUND_CASH+300)

extern const char szOk[];
extern const char szBad[];
