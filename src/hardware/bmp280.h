#pragma once


#define BMP280_ID   0x58        // Идентификатор чипа BMP280, содержится в регистре BMPXXX_ADDRR_ID.


/*
  инициализация датчика
*/
bool bmp_init(void);

uint32_t bmp_temperature(void);

uint32_t bmp_pressure(void);
