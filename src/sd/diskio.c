/*-----------------------------------------------------------------------/
/  PFF - Generic low level disk control module            (C)ChaN, 2014
/------------------------------------------------------------------------/
/
/  Copyright (C) 2014, ChaN, all right reserved.
/
/ * This software is a free software and there is NO WARRANTY.
/ * No restriction on use. You can use, modify and redistribute it for
/   personal, non-profit or commercial products UNDER YOUR RESPONSIBILITY.
/ * Redistributions of source code must retain the above copyright notice.
/-----------------------------------------------------------------------*/
#include "..\config.h"

#include <avr/io.h>
#include <util/delay.h>

#include "diskio.h"


//#include "..\lstdio.h"
//#include "..\text.h"


/*--------------------------------------------------------------------------

   Module Private Functions

---------------------------------------------------------------------------*/

/* Definitions for MMC/SDC command */
#define CMD0    (0x40+0)        /* GO_IDLE_STATE */
#define CMD1    (0x40+1)        /* SEND_OP_COND (MMC) */
#define ACMD41  (0xC0+41)       /* SEND_OP_COND (SDC) */
#define CMD8    (0x40+8)        /* SEND_IF_COND */
#define CMD16   (0x40+16)       /* SET_BLOCKLEN */
#define CMD17   (0x40+17)       /* READ_SINGLE_BLOCK */
#define CMD24   (0x40+24)       /* WRITE_BLOCK */
#define CMD55   (0x40+55)       /* APP_CMD */
#define CMD58   (0x40+58)       /* READ_OCR */


/* Card type flags (CardType) */
#define CT_MMC                          0x01    /* MMC ver 3 */
#define CT_SD1                          0x02    /* SD ver 1 */
#define CT_SD2                          0x04    /* SD ver 2 */
#define CT_BLOCK                        0x08    /* Block addressing */


volatile static BYTE CardType;

BYTE disk_getcardtype(void)
{
    return CardType;
}

void init_spi(void)
{
    configure_pin_mosi();
    configure_pin_sck();
    configure_pin_ss();
    configure_pin_cs();
    configure_pin_miso();
    configure_port_miso |= _BV(configure_bit_miso);         // pull up
    deselect();

    // initialize SPI with lowest frequency; max. 400kHz during identification mode of card
    SPCR = (0 << SPIE) | // SPI Interrupt Enable
           (1 << SPE)  | // SPI Enable
           (0 << DORD) | // Data Order: MSB first
           (1 << MSTR) | // Master mode
           (0 << CPOL) | // Clock Polarity: SCK low when idle
           (0 << CPHA) | // Clock Phase: sample on rising SCK edge
           (1 << SPR1) | // Clock Frequency: f_OSC / 128
           (1 << SPR0);
    SPSR &= ~(1 << SPI2X); // No doubled clock frequency

}

void normal_spi(void)
{
    SPCR = (1<<SPE) | (1<<MSTR);   // SCK = FOsc / 4
//    SPSR = 0;
    SPSR |= (1 << SPI2X); // Doubled Clock Frequency: f_OSC / 2
}

void xmit_spi(BYTE b)
{
    SPDR = b;
    // wait for byte to be shifted out
    while (!(SPSR & (1 << SPIF)));
    SPSR &= ~(1 << SPIF);
}

BYTE rcv_spi(void)
{
    SPDR = 0xff;
    while (!(SPSR & _BV(SPIF)));
    SPSR &= ~ _BV(SPIF);
    return SPDR;
}


/*-----------------------------------------------------------------------*/
/* Send a command packet to MMC                                          */
/*-----------------------------------------------------------------------*/

static BYTE send_cmd (
        BYTE cmd,               /* 1st byte (Start + Index) */
        DWORD arg               /* Argument (32 bits) */
)
{
        BYTE n, res;


        if (cmd & 0x80) {       /* ACMD<n> is the command sequense of CMD55-CMD<n> */
                cmd &= 0x7F;
                res = send_cmd(CMD55, 0);
                if (res > 1) return res;
        }

        /* Select the card */
        select();
        rcv_spi();

        /* Send a command packet */
        xmit_spi(cmd);                                          /* Start + Command index */
        xmit_spi((BYTE)(arg >> 24));            /* Argument[31..24] */
        xmit_spi((BYTE)(arg >> 16));            /* Argument[23..16] */
        xmit_spi((BYTE)(arg >> 8));                     /* Argument[15..8] */
        xmit_spi((BYTE)arg);                            /* Argument[7..0] */
//        n = 0x01;                                                       /* Dummy CRC + Stop */
        n = 0xFF;                                                       /* Dummy CRC + Stop */
        if (cmd == CMD0) n = 0x95;                      /* Valid CRC for CMD0(0) */
        if (cmd == CMD8) n = 0x87;                      /* Valid CRC for CMD8(0x1AA) */
        xmit_spi(n);

        /* Receive a command response */
        for (n = 0; n < 10; n++)
        {
            res = rcv_spi();
            if (res != 0xFF)
                break;
        }
        return res;                     /* Return with the response value */
}


/*--------------------------------------------------------------------------

   Public Functions

---------------------------------------------------------------------------*/

/*-----------------------------------------------------------------------*/
/* Initialize Disk Drive                                                 */
/*-----------------------------------------------------------------------*/

DSTATUS disk_initialize (void)
{
    BYTE cmd, ty, ocr[4];
    UINT tmr;
    UINT n;

    init_spi();                                                     /* Initialize ports to control MMC */
    _delay_ms(10);                             /* 10ms delay */
    //_delay_ms(100);                             /* 10ms delay */
    select();
    for (n = 0; n < 10; n++) rcv_spi();        /* 80 Dummy clocks with CS=H */

    ty = 0;

    // card reset

    for (n = 0; ; ++n)
    {
        if (send_cmd(CMD0, 0) == 1)
            break;
        if (n == 0x1FF)
        {
            normal_spi();
            deselect();
            return STA_NOINIT;
        }
    }

    // check for version of SD card specification


    if (send_cmd(CMD8, 0x1AA) == 1)  // (0x100 | 0xaa)      SDv2
    {
        for (n = 0; n < 4; n++)
            ocr[n] = rcv_spi();             /* Get trailing return value of R7 resp */
        if (ocr[2] == 0x01 && ocr[3] == 0xAA) /* The card can work at vdd range of 2.7-3.6V */
        {
            for (tmr = 10000; tmr && send_cmd(ACMD41, 1UL << 30); tmr--)
                _delay_us(100);       /* Wait for leaving idle state (ACMD41 with HCS bit) */
            if (tmr && send_cmd(CMD58, 0) == 0) /* Check CCS bit in the OCR */
            {
                for (n = 0; n < 4; n++)
                    ocr[n] = rcv_spi();
                ty = (ocr[0] & 0x40) ? CT_SD2 | CT_BLOCK : CT_SD2;      /* SDv2 (HC or SC) */
            }
        }
    } else {                               /* SDv1 or MMCv3 */
        if (send_cmd(ACMD41, 0) <= 1)
        {
            ty = CT_SD1; cmd = ACMD41;      /* SDv1 */
        } else {
            ty = CT_MMC; cmd = CMD1;        /* MMCv3 */
        }
        for (tmr = 10000; tmr && send_cmd(cmd, 0); tmr--) /* Wait for leaving idle state */
            _delay_us(100);
        if (!tmr || send_cmd(CMD16, 512) != 0) /* Set R/W block length to 512 */
            ty = 0;
    }
    CardType = ty;
    deselect();
    rcv_spi();
    normal_spi();
    return ty ? 0 : STA_NOINIT;
}



/*-----------------------------------------------------------------------*/
/* Read partial sector                                                   */
/*-----------------------------------------------------------------------*/

DRESULT disk_readp (
        BYTE *buff,             /* Pointer to the read buffer (NULL:Read bytes are forwarded to the stream) */
        DWORD sector,   /* Sector number (LBA) */
        UINT offset,    /* Byte offset to read from (0..511) */
        UINT count              /* Number of bytes to read (ofs + cnt mus be <= 512) */
)
{
        DRESULT res;
        BYTE rc;
        UINT bc;


    if (!(CardType & CT_BLOCK))    // Convert to byte address if needed
        sector *= 512;
    res = RES_ERROR;
    select();
    rcv_spi();
    if (send_cmd(CMD17, sector) == 0)         // READ_SINGLE_BLOCK
    {
        bc = 40000;
        do                                    // Wait for data packet
        {
            rc = rcv_spi();
        } while (rc == 0xFF && --bc);

        if (rc == 0xFE)                 // A data packet arrived
        {
            bc = 514 - offset - count;
            while (offset--)            // Skip leading bytes
                rcv_spi();
            // Receive a part of the sector
            do
            {
                *buff++ = rcv_spi();
            } while (--count);

            // Skip trailing bytes and CRC
            do
            {
                rcv_spi();
            } while (--bc);

            res = RES_OK;
        }
    }

    deselect();
    rcv_spi();

    return res;
}

