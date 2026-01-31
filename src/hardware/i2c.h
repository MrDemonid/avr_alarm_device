#pragma once

#include <stdbool.h>
#include <avr/io.h>


#define I2C_READ    1
#define I2C_WRITE   0

// I2C clock in Hz
#define SCL_CLOCK  100000L


void i2c_init(void);
bool i2c_sendAddress(uint8_t address);
bool i2c_start(void);
bool i2c_stop(void);

bool i2c_sendByte(uint8_t byte);

bool i2c_receiveByteACK(uint8_t *byte);
bool i2c_receiveByteNACK(uint8_t *byte);
