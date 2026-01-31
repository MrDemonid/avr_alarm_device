#include "../config.h"

#include <avr/interrupt.h>
#include <util/twi.h>

#include "i2c.h"


void i2c_init(void)
{
    cli();
    TWSR = 0;                           // no prescaler
#if F_CPU < 3600000UL
    TWBR = 10;                          // самое малое значение TWBR
#else
    TWBR = ((F_CPU/SCL_CLOCK)-16)/2;    // must be > 10 for stable operation
#endif
    sei();
}

static void i2c_wait(void)
{
    // wait until transmission completed
    uint16_t cnt = 0;
    while ( !(TWCR & _BV(TWINT)) )
    {
        if ( --cnt == 0 )
            break;
    }
}


bool i2c_start(void)
{
    TWCR = _BV(TWINT)|_BV(TWEN)|_BV(TWSTA); // send START condition
    i2c_wait();
    return TW_STATUS == TW_START;
}


bool i2c_sendAddress(uint8_t address)
{
    uint8_t status;

    if ( (address & 0x01) == 0 )
    {
        status = TW_MT_SLA_ACK;
    } else {
        status = TW_MR_SLA_ACK;
    }

    TWDR = address;
    TWCR = _BV(TWINT)|_BV(TWEN);
    i2c_wait();

    return (TWSR & 0xF8) == status;
}


bool i2c_sendByte(uint8_t byte)
{
    TWDR = byte;
    TWCR = _BV(TWINT)| _BV(TWEN);
    i2c_wait();

    return (TWSR & 0xF8) == TW_MT_DATA_ACK;
}


bool i2c_receiveByteACK(uint8_t *byte)
{
    bool result;

    TWCR = _BV(TWEA)|_BV(TWINT)|_BV(TWEN);
    i2c_wait();
    result = (TWSR & 0xF8) == TW_MR_DATA_ACK;
    *byte = TWDR;
    return result;
}


bool i2c_receiveByteNACK(uint8_t *byte)
{
    bool result;

    TWCR =_BV(TWINT)|_BV(TWEN);
    i2c_wait();
    result = (TWSR & 0xF8) == TW_MR_DATA_NACK;
    *byte = TWDR;
    return result;
}


bool i2c_stop(void)
{
    uint16_t cnt;

    cnt = 0;
    TWCR = _BV(TWINT)|_BV(TWEN)|_BV(TWSTO); // send STOP condition
    while ( TWCR & _BV(TWSTO) )
    {
        if ( --cnt == 0 )
        {
            return false;
        }
    }
    return true;
}

