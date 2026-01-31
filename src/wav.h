#pragma once

#include <stdbool.h>
#include <stdint.h>

// управление питанием усилителя
#define DAC_POWER_PORT      PORTE
#define DAC_POWER_PIN       5

/*
    инициализация пина питания на выход
*/
#define DAC_POWER_INIT()    sbi(DDR(DAC_POWER_PORT),DAC_POWER_PIN)
/*
    включение питания
*/
#define DAC_POWER_ON()      cbi(DAC_POWER_PORT, DAC_POWER_PIN)

/*
    выключение питания
*/
#define DAC_POWER_OFF()     sbi(DAC_POWER_PORT, DAC_POWER_PIN)

/*
    DAC на выход
*/
#define DAC_INIT()          (DDRC = 0xFF)






#define PLAY_WAV_OK                     0
#define PLAY_WAV_IO_ERROR               1
#define PLAY_WAV_WRONG_FORMAT           2


extern uint16_t int1Ticks;      // подсчет прерываний
extern uint16_t int1TickPerSec; // прерываний в четверть секунды (11-44 КГц)


/*
    управление питанием усилителя
*/

/*
    инициализация портов ковокса и усилителя (если нужно)
*/
void init_wav(void);

/*
    задает громкость
*/
void wav_volume(uint8_t vol);


/*
    открывает файл WAV и инициализирует плеер (возвращает код PLAY_WAV_xxx)
*/
uint8_t wav_open(const char* fileName);

/*
    старт проигрывания открытого файла и остановка
*/
void wav_startplay(void);
void wav_stopplay(void);

void wav_play(const char* fname);

/*
    подгрузка файла с диска (возвращает FALSE если файл проигран полностью)
*/
bool wav_proceed(void);
