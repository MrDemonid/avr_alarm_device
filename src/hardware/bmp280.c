#include "../config.h"

#include <avr/eeprom.h>
#include <avr/io.h>
#include <stdbool.h>

#include "bmp280.h"
#include "i2c.h"


// Адреса регистров содержащих калибровочные коэффициенты
#define BMP280_ADDRR_T1     0x88        // 0x88 - 0x89
#define BMP280_ADDRR_T2     0x8A        // 0x8A - 0x8B
#define BMP280_ADDRR_T3     0x8C        // 0x8C - 0x8D
#define BMP280_ADDRR_P1     0x8E        // 0x8E - 0x8F
#define BMP280_ADDRR_P2     0x90        // 0x90 - 0x91
#define BMP280_ADDRR_P3     0x92        // 0x92 - 0x93
#define BMP280_ADDRR_P4     0x94        // 0x94 - 0x95
#define BMP280_ADDRR_P5     0x96        // 0x96 - 0x97
#define BMP280_ADDRR_P6     0x98        // 0x98 - 0x99
#define BMP280_ADDRR_P7     0x9A        // 0x9A - 0x9B
#define BMP280_ADDRR_P8     0x9C        // 0x9C - 0x9D
#define BMP280_ADDRR_P9     0x9E        // 0x9E - 0x9F
// Адреса регистров общих для BMP датчиков
#define BMPXXX_ADDRR_ID     0xD0        // идентификатор чипа
#define BMPXXX_ADDRR_VER    0xD1        // версия прошивки чипа
#define BMPXXX_ADDRR_RESET  0xE0        // Регистр программной перезагрузки
#define BMPXXX_ADDRR_CTRL   0xF4        // флаги и биты управления
#define BMPXXX_ADDRR_CONFIG 0xF5        // флаги и биты управления
// Адреса регистров хранящих результаты вычислений:
#define BMP280_ADDRR_PRES   0xF7        // 0xF7 - 0xF9 Регистр данных давления чипа BMP280
#define BMP280_ADDRR_TEMP   0xFA        // 0xFA - 0xFC Регистр данных температуры чипа BMP280

#define BMP280_ADDRESS      0xEC        //0x76

// BMPXXX_ADDRR_CTRL
#define BMP_CTRL_POW_SLEEP  0x00        // режим сна
#define BMP_CTRL_POW_NORMAL 0x03        // нормальный режим
#define BMP_CTRL_POW_FORCED 0x01        // режим опроса

#define BMP_CTRL_PR_OFF     0x00        // точность давления
#define BMP_CTRL_PR_VLOW    (0x01<<2)   // 16 bit
#define BMP_CTRL_PR_LOW     (0x02<<2)   // 17 bit
#define BMP_CTRL_PR_STD     (0x03<<2)   // 18 bit
#define BMP_CTRL_PR_HIGH    (0x04<<2)   // 19 bit
#define BMP_CTRL_PR_VHIGH   (0x07<<2)   // 20 bit

#define BMP_CTRL_TM_OFF     0x00        // точность температуры
#define BMP_CTRL_TM_VLOW    (0x01<<5)   // 16 bit
#define BMP_CTRL_TM_LOW     (0x02<<5)   // 17 bit
#define BMP_CTRL_TM_STD     (0x03<<5)   // 18 bit
#define BMP_CTRL_TM_HIGH    (0x04<<5)   // 19 bit
#define BMP_CTRL_TM_VHIGH   (0x07<<5)   // 20 bit

// BMPXXX_ADDRR_CONFIG
#define BMP_CONF_SPI_ON     0x01        // SPI_ENABLE

#define BMP_CONF_IIR_OFF    0x00        // фильтр
#define BMP_CONF_IIR_x2     (0x1<<2)
#define BMP_CONF_IIR_x4     (0x2<<2)
#define BMP_CONF_IIR_x8     (0x3<<2)
#define BMP_CONF_IIR_x16    (0x4<<2)   // Для стандартного режима

#define BMP_CONF_TSB_500us  (0<<5)      // опрос через 5 миллисекунд
#define BMP_CONF_TSB_62ms   (1<<5)
#define BMP_CONF_TSB_125ms  (2<<5)
#define BMP_CONF_TSB_250ms  (3<<5)
#define BMP_CONF_TSB_500ms  (4<<5)
#define BMP_CONF_TSB_1000ms (5<<5)
#define BMP_CONF_TSB_2000ms (6<<5)
#define BMP_CONF_TSB_4000ms (7<<5)      // опрос через 4 секунды


// калибровочные константы
static uint16_t bmpT1;
static int16_t bmpT2;
static int16_t bmpT3;
static uint16_t bmpP1;
static int16_t bmpP2;
static int16_t bmpP3;
static int16_t bmpP4;
static int16_t bmpP5;
static int16_t bmpP6;
static int16_t bmpP7;
static int16_t bmpP8;
static int16_t bmpP9;

static uint32_t t_fine;


uint8_t bmp_readByte(uint8_t reg)
{
    uint8_t b0;

    i2c_init();
    // задаем адрес регистра для чтения
    if (!i2c_start() || !i2c_sendAddress(BMP280_ADDRESS | I2C_WRITE) || !i2c_sendByte(reg) || !i2c_stop())
    {
        i2c_stop();
        return 0;
    }

    if (!i2c_start() || !i2c_sendAddress(BMP280_ADDRESS | I2C_READ) || !i2c_receiveByteNACK(&b0) || !i2c_stop())
    {
        i2c_stop();
        return 0;
    }
    return b0;
}

uint16_t bmp_readWord(uint8_t reg)
{
    uint8_t b0, b1;
    uint16_t data;

    b0 = bmp_readByte(reg);
    b1 = bmp_readByte(reg + 1);
    data = b1;
    data <<= 8;
    data |= b0;
    return data;
}


int16_t bmp_readInt(uint8_t reg) { return (int16_t)bmp_readWord(reg); }

uint32_t bmp_readDword(uint8_t reg)
{
    uint8_t b0, b1, b2;
    uint32_t data;

    b0 = bmp_readByte(reg);
    b1 = bmp_readByte(reg + 1);
    b2 = bmp_readByte(reg + 2);
    data = b0;
    data <<= 8;
    data |= b1;
    data <<= 8;
    data |= b2;
    return data;
}


bool bmp_writebyte(uint8_t reg, uint8_t n)
{
    i2c_init();
    if (!i2c_start() || !i2c_sendAddress(BMP280_ADDRESS | I2C_WRITE) || !i2c_sendByte(reg) || !i2c_sendByte(n) ||
        !i2c_stop())
    {
        i2c_stop();
        return 0;
    }
    i2c_stop();
    return 1;
}


bool bmp_init(void)
{
    uint8_t valID;

    valID = bmp_readByte(BMPXXX_ADDRR_ID);
    if (valID != BMP280_ID)
        return false;

    // Читаем калибровочные коэффициенты
    bmpT1 = bmp_readWord(BMP280_ADDRR_T1);
    bmpT2 = bmp_readInt(BMP280_ADDRR_T2);
    bmpT3 = bmp_readInt(BMP280_ADDRR_T3);
    bmpP1 = bmp_readWord(BMP280_ADDRR_P1);
    bmpP2 = bmp_readInt(BMP280_ADDRR_P2);
    bmpP3 = bmp_readInt(BMP280_ADDRR_P3);
    bmpP4 = bmp_readInt(BMP280_ADDRR_P4);
    bmpP5 = bmp_readInt(BMP280_ADDRR_P5);
    bmpP6 = bmp_readInt(BMP280_ADDRR_P6);
    bmpP7 = bmp_readInt(BMP280_ADDRR_P7);
    bmpP8 = bmp_readInt(BMP280_ADDRR_P8);
    bmpP9 = bmp_readInt(BMP280_ADDRR_P9);

    // Устанавливаем точность
    // фильтр: x16, автообновление каждые 4 сек.,
    // стандартная точность давления (18 bit) и низкая темпереатуры (16 bit)
    bmp_writebyte(BMPXXX_ADDRR_CONFIG, BMP_CONF_IIR_x16 | BMP_CONF_TSB_4000ms);
    bmp_writebyte(BMPXXX_ADDRR_CTRL, BMP_CTRL_POW_NORMAL | BMP_CTRL_PR_STD | BMP_CTRL_TM_VLOW);

    // Инициируем чтение для получения текущего атмосферного давления
    bmp_temperature();
    bmp_pressure();
    return true;
}


// Returns temperature in DegC, resolution is 0.01 DegC. Output value of "5123" equals 51.23 DegC.
// t_fine carries fine temperature as global value
uint32_t bmp_temperature(void)
{
    uint32_t var1, var2, T;
    int32_t adc_T;

    adc_T = (int32_t)bmp_readDword(BMP280_ADDRR_TEMP) >> 4;

    var1 = ((((adc_T >> 3) - ((uint32_t)bmpT1 << 1))) * ((uint32_t)bmpT2)) >> 11;
    var2 =
        (((((adc_T >> 4) - ((uint32_t)bmpT1)) * ((adc_T >> 4) - ((uint32_t)bmpT1))) >> 12) * ((uint32_t)bmpT3)) >> 14;
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    if (T > 9990)
        T = 9990;
    return T;
}

// Returns pressure in Pa as unsigned 32 bit integer. Output value of "96386" equals 96386 Pa = 963.86 hPa
uint32_t bmp_pressure(void)
{
    uint32_t p;

    int32_t adc_P = (int32_t)bmp_readDword(BMP280_ADDRR_PRES) >> 4;
    int32_t var1 = ((int32_t)t_fine >> 1) - 64000;
    int32_t var1s2 = (var1 >> 2) * (var1 >> 2);
    int32_t var2 = (var1s2 >> 11) * (int32_t)bmpP6;

    var2 = (var2 + ((var1 * (int32_t)bmpP5) << 1)) >> 2;
    var2 = var2 + ((int32_t)bmpP4 << 16);

    var1 = (((bmpP3 * (var1s2 >> 13)) >> 3) + ((((int32_t)bmpP2) * var1) >> 1)) >> 18;
    var1 = ((32768 + var1) * (int32_t)bmpP1) >> 15;
    if (var1 == 0)
    {
        return 0; // avoid exception caused by division by zero
    }
    p = ((uint32_t)(1048576 - adc_P) - (var2 >> 12)) * 3125;
    if (p < 0x80000000)
    {
        p = (p << 1) / (uint32_t)var1;
    }
    else
    {
        p = (p / (uint32_t)var1) * 2;
    }
    var1 = ((int32_t)bmpP9 * (int32_t)( ((p >> 3) * (p >> 3)) >> 13)) >> 12;
    var2 = ((int32_t)(p >> 2) * (int32_t)bmpP8) >> 13;
    p = (uint32_t)((int32_t)p + ((var1 + var2 + bmpP7) >> 4));
    p = p * 10000;
    p = p / 133322;
    return p;
}

