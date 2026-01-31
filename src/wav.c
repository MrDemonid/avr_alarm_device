#include "config.h"

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#include <avr/eeprom.h>
#include <string.h>

#include "sd/pff.h"

#include "wav.h"
#include "lcd.h"
#include "text.h"
#include "keyb.h"
#include "lstdio.h"

#include "bitmap/wavdef.h"


// размер буфера под wav-файл и его середина
#define WAV_BUF_SIZE    512
#define HALF_BUF        (WAV_BUF_SIZE/2)

/*
  структура wav-файла
*/
typedef struct {
    uint32_t id;
    uint32_t size;
} CHUNK;

typedef struct {
    CHUNK    c;
    uint32_t sign;
} HEADER;

typedef struct {
    uint16_t compression;       // 1 - PCM без компрессии
    uint16_t numChannels;       // количество каналов, пока только 1
    uint32_t sampleRate;        // частота дискредитации (выборок в секунду)
    uint32_t BytesPerSec;       // байт в секунду через DAC = sampleRate * blockAlign
    uint16_t blockAlign;        // = байт в одной выборке = bitsPerSample/8 * numChannels
    uint16_t bitsPerSample;     // бит на выборку
} FMT;


/*
  статус проигрывателя
*/
typedef enum {ST_LO_BUF, ST_HI_BUF, ST_STOP} PLSTATE;


/*
  буфер для чтения файла
*/
static uint8_t  wavBuff[WAV_BUF_SIZE];
static uint16_t wavPos;
static uint32_t wavSize;
uint16_t wavTicks;              // переиод проигрываемой мелодии в тиках таймера

PLSTATE playState;              // текущее состояние проигрывателя
bool    wavSD;                  // TRUE если присутствует SD
const char * wavDefault;        // указатель на файл в памяти программ

/*

*/
uint16_t int1Ticks;      // подсчет прерываний
uint16_t int1TickPerSec; // прерываний в секунду (11-44 КГц)


static uint8_t fdivs[256];      // таблица для быстрого деления


void init_wav(void)
{
    uint8_t vol;

    // настраиваем пин питания и отключаем его
    DAC_POWER_INIT();
    DAC_INIT();                 // порт ковокса на выход
    wav_stopplay();
    // устанавливаем громкость
    vol = eeprom_read_byte(VOLUME_OFFSET);
    if (vol > 100)
    {
        vol = 100;
        eeprom_write_byte(VOLUME_OFFSET, vol);
    }
    wav_volume(vol);
}


/*
  последовательное чтение данных из открытого файла или памяти программ
*/
uint8_t wav_read (void* buff, uint16_t size, uint16_t* br)
{
    char *p;
    uint16_t n;

    if (wavSD)
    {
        return pf_read(buff, size, br);
    } else {

        p = buff;
        n = 0;
        while (size)
        {
            *p = pgm_read_byte(wavDefault);
            p++;
            wavDefault++;
            n++;
            size--;
        }
        *br = n;
        return FR_OK;
    }
}


/*
  установка громкости проигрывания файла
*/
void wav_volume(uint8_t vol)
{
    uint16_t i;

    for (i = 0; i < 256; i++)
    {
        fdivs[i] = ((uint16_t)(i * vol)) / 100;
    }
}


char skipBytes(uint32_t n)
{
    uint32_t t, d;
    uint16_t br;

    d = 0;
    while (n > 3)
    {
        if (wav_read(&t, 4, &br) != FR_OK)
            return 0;
        if (br != 4)
            return 0;
        n = n - 4;
        d += 4;
    }
    while (n)
    {
        if (wav_read(&t, 1, &br) != FR_OK)
            return 0;
        if (br != 1)
            return 0;
        n--;
        d++;
    }
    return 1;
}

/*
  открывает файл WAV и инициализирует плеер (возвращает код PLAY_WAV_xxx)
*/
uint8_t wav_open(const char* fileName)
{
    HEADER head;
    CHUNK  cn;
    FMT    fmt;
    uint16_t br;


    strupr((char *) fileName);
    wavTicks = (uint32_t)F_CPU / 22050;
    int1TickPerSec = 22050 / 4;
    int1Ticks = 0;
    wavSize = 0;
    wavSD = 1;
    if (pf_open(fileName) != FR_OK)
    {
        wavSD = 0;
        // открываем файл в PROGMEM
        wavDefault = &defSnd[0];
//        return PLAY_WAV_IO_ERROR;
    }
    // считываем заголовок RIFF WAVE
    if (wav_read(&head, sizeof(head), &br) != FR_OK)
        return PLAY_WAV_IO_ERROR;
    // проверяем заголовок
    if (head.c.id != 0x46464952)
        return PLAY_WAV_WRONG_FORMAT;
    if (head.sign != 0x45564157)
        return PLAY_WAV_WRONG_FORMAT;

    // ищем секцию 'fmt '
    while (cn.id != 0x20746d66)
    {
        if (wav_read(&cn, sizeof(cn), &br) != FR_OK)
            return PLAY_WAV_IO_ERROR;
        if (br != sizeof(cn))
            return PLAY_WAV_IO_ERROR;
        if (cn.id == 0x20746d66)
            break;
        skipBytes(cn.size);
    }
    // читаем секцию fmt
    if (wav_read(&fmt, sizeof(fmt), &br) != FR_OK)
        return PLAY_WAV_IO_ERROR;
    if (br != sizeof(fmt))
        return PLAY_WAV_IO_ERROR;
    // проверяем параметры файла
    if (fmt.compression != 1)        // 1 - PCM без компрессии
        return PLAY_WAV_WRONG_FORMAT;
    if (fmt.numChannels != 1)        // mono
        return PLAY_WAV_WRONG_FORMAT;
    if (fmt.sampleRate != fmt.BytesPerSec)
        return PLAY_WAV_WRONG_FORMAT;
    if (fmt.bitsPerSample != 8)
        return PLAY_WAV_WRONG_FORMAT;
    // пропускаем лишние байты
    if (cn.size > sizeof(fmt))
        skipBytes(cn.size - sizeof(fmt));

    // ищем секцию 'DATA'
    while (cn.id != 0x61746164)
    {
        if (wav_read(&cn, sizeof(cn), &br) != FR_OK)
            return PLAY_WAV_IO_ERROR;
        if (br != sizeof(cn))
            return PLAY_WAV_IO_ERROR;
        if (cn.id == 0x61746164)
            break;
        skipBytes(cn.size);
    }
    wavSize = cn.size;
    wavTicks = (uint32_t)F_CPU / fmt.sampleRate;
    // заполняем буфер
    if (wav_read(&wavBuff, WAV_BUF_SIZE, &br) != FR_OK)
        return PLAY_WAV_IO_ERROR;
    wavPos = 0;
    int1TickPerSec = fmt.sampleRate / 4;
    playState = ST_LO_BUF;
    return PLAY_WAV_OK;
}


/*
  старт проигрывания открытого файла
*/
void wav_startplay(void)
{
    PORTC = 0;
    // конфигурируем T/C1
    cli();
    TIMSK &= ~_BV(OCIE1A);          // запрещаем прерывание на время настройки
    TCCR1A = 0x00;                  // нормальный режим для таймера
    TCNT1 = 0;                      // начальное значение таймера
    OCR1A = wavTicks;

    TIMSK |= _BV(OCIE1A);           // прерывание по совпадению для таймера
    TCCR1B = _BV(CS10);             // пуск без делителя частоты
    sei();

}

/*
  подгрузка файла с диска (возвращает FALSE если файл проигран полностью)
*/
bool wav_proceed(void)
{
    uint16_t br;

    if (wavSize > 0)
    {
        switch (playState)
        {
            case ST_LO_BUF:
                if (wavPos >= HALF_BUF)
                {
                    wav_read(&wavBuff[0], HALF_BUF, &br);
                    if (br == 0)
                        playState = ST_STOP;
                    else
                        playState = ST_HI_BUF;
                }
                break;

            case ST_HI_BUF:
                if (wavPos < HALF_BUF)
                {
                    wav_read(&wavBuff[HALF_BUF], HALF_BUF, &br);
                    if (br == 0)
                        playState = ST_STOP;
                    else
                        playState = ST_LO_BUF;
                }
                break;

            case ST_STOP:
                break;          // просто ожидаем конца проигрывания
            default:
                break;
        } // switch
        return 1;
    } else {
        return 0;
    }
}

void wav_stopplay(void)
{
    TIMSK &= ~_BV(OCIE1A);      // отключаем прерывание
    PORTC = 0;
}


void wav_play(const char* fname)
{
    uint8_t res;
    char buff[16];

    DAC_POWER_ON();
    res = wav_open((char *) fname);
    if (res == PLAY_WAV_OK)
    {
        wav_startplay();
        while (wav_proceed())
        {
            if (keyHit())
            {
                wav_stopplay();
                while (keyHit());
                break;
            };
        }
        wav_stopplay();
    } else {
        lxsprintf(buff, FSTR("code: %u"), (uint16_t) res);
        drawMessageBox((uint8_t *) "ERROR", (uint8_t *) buff, COLOR_WHITE, COLOR_LIGHTCYAN, COLOR_RED);
        keyGet();
        while (keyHit());
    }
    DAC_POWER_OFF();
}


ISR(TIMER1_COMPA_vect)
{
    TCNT1 = 0;
    if (wavSize > 0)
    {
        PORTC = fdivs[wavBuff[wavPos]];
        wavPos++;
        wavPos &= (WAV_BUF_SIZE-1);
        wavSize--;
    }
    int1Ticks++;
}
