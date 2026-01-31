#include "config.h"
#include <avr/pgmspace.h>
#include <stdio.h>
#include <stdlib.h>
#include <util/delay.h>

#include "lcd.h"

#define GLCD_DESELECT() sbi(CONTROLLER_CS_PORT, CONTROLLER_CS_PIN)
#define GLCD_SELECT() cbi(CONTROLLER_CS_PORT, CONTROLLER_CS_PIN)
#define GLCD_DC_LOW() cbi(CONTROLLER_DC_PORT, CONTROLLER_DC_PIN)
#define GLCD_DC_HIGH() sbi(CONTROLLER_DC_PORT, CONTROLLER_DC_PIN)
#define GLCD_RESET_LOW() cbi(CONTROLLER_RST_PORT, CONTROLLER_RST_PIN)
#define GLCD_RESET_HIGH() sbi(CONTROLLER_RST_PORT, CONTROLLER_RST_PIN)
#define GLCD_HIGHLIGHT() cbi(CONTROLLER_HL_PORT, CONTROLLER_HL_PIN)
#define GLCD_BLANK() sbi(CONTROLLER_HL_PORT, CONTROLLER_HL_PIN)


#define ST7735_NOP      0x00    // No Operation
#define ST7735_SWRESET  0x01    // Software reset
#define ST7735_RDDID    0x04    // Read Display ID
#define ST7735_RDDST    0x09    // Read Display Status

#define ST7735_SLPIN    0x10    // Sleep in & booster off
#define ST7735_SLPOUT   0x11    // Sleep out & booster on
#define ST7735_PTLON    0x12    // Partial mode on
#define ST7735_NORON    0x13    // Partial off (Normal)

#define ST7735_INVOFF   0x20    // Display inversion off
#define ST7735_INVON    0x21    // Display inversion on
#define ST7735_GAMSET   0x26    // Gamma curve select
#define ST7735_DISPOFF  0x28    // Display off
#define ST7735_DISPON   0x29    // Display on
#define ST7735_CASET    0x2A    // Column address set
#define ST7735_RASET    0x2B    // Row address set
#define ST7735_RAMWR    0x2C    // Memory write
#define ST7735_RAMRD    0x2E    // Memory read

#define ST7735_PTLAR    0x30    // Partial start/end address set
#define ST7735_VSCLDEF  0x33    // Vertical Scroll Definition
#define ST7735_MADCTL   0x36    // Memory data access control
#define ST7735_VSSADRS  0x37    // Vertical scroll start address
#define ST7735_PIXFMT   0x3A    // Interface pixel format

#define ST7735_FRMCTR1  0xB1
#define ST7735_FRMCTR2  0xB2
#define ST7735_FRMCTR3  0xB3
#define ST7735_INVCTR   0xB4
#define ST7735_DISSET5  0xB6

#define ST7735_PWCTR1   0xC0
#define ST7735_PWCTR2   0xC1
#define ST7735_PWCTR3   0xC2
#define ST7735_PWCTR4   0xC3
#define ST7735_PWCTR5   0xC4
#define ST7735_VMCTR1   0xC5
#define ST7735_VCMOFS   0xC7

#define ST7735_RDID1    0xDA
#define ST7735_RDID2    0xDB
#define ST7735_RDID3    0xDC
#define ST7735_RDID4    0xDD

#define ST7735_GAMRSEL  0xF2
#define ST7735_PWCTR6   0xFC

#define ST7735_GMCTRP1  0xE0
#define ST7735_GMCTRN1  0xE1


#if defined(__GAMMASET1)
const uint8_t pGammaSet[15] PROGMEM = {0x36, 0x29, 0x12, 0x22, 0x1C, 0x15, 0x42, 0xB7,
                                       0x2F, 0x13, 0x12, 0x0A, 0x11, 0x0B, 0x06};
const uint8_t nGammaSet[15] PROGMEM = {0x09, 0x16, 0x2D, 0x0D, 0x13, 0x15, 0x40, 0x48,
                                       0x53, 0x0C, 0x1D, 0x25, 0x2E, 0x34, 0x39};
#elif defined(__GAMMASET2)
const uint8_t pGammaSet[15] PROGMEM = {0x3F, 0x21, 0x12, 0x22, 0x1C, 0x15, 0x42, 0xB7,
                                       0x2F, 0x13, 0x02, 0x0A, 0x01, 0x00, 0x00};
const uint8_t nGammaSet[15] PROGMEM = {0x09, 0x18, 0x2D, 0x0D, 0x13, 0x15, 0x40, 0x48,
                                       0x53, 0x0C, 0x1D, 0x25, 0x2E, 0x24, 0x29};
#elif defined(__GAMMASET3)
const uint8_t pGammaSet[15] PROGMEM = {0x3F, 0x26, 0x23, 0x30, 0x28, 0x10, 0x55, 0xB7,
                                       0x40, 0x19, 0x10, 0x1E, 0x02, 0x01, 0x00};
const uint8_t nGammaSet[15] PROGMEM = {0x09, 0x18, 0x2D, 0x0D, 0x13, 0x15, 0x40, 0x48,
                                       0x53, 0x0C, 0x1D, 0x25, 0x2E, 0x24, 0x29};
#else
const uint8_t pGammaSet[15] PROGMEM = {0x3F, 0x25, 0x1C, 0x1E, 0x20, 0x12, 0x2A, 0x90,
                                       0x24, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00};
const uint8_t nGammaSet[15] PROGMEM = {0x20, 0x20, 0x20, 0x20, 0x05, 0x15, 0x00, 0xA7,
                                       0x3D, 0x18, 0x25, 0x2A, 0x2B, 0x2B, 0x3A};
#endif


#ifndef _swap_int16_t
#define _swap_int16_t(a, b)                                                                                            \
    {                                                                                                                  \
        int16_t t = a;                                                                                                 \
        a = b;                                                                                                         \
        b = t;                                                                                                         \
    }
#endif


static void lcd_reset(void)
{
    // Toggle RST low to reset. Minimum pulse 100ns on datasheet.
    GLCD_SELECT();
    GLCD_RESET_HIGH();
    _delay_ms(250);
    GLCD_RESET_LOW();
    _delay_ms(250);
    GLCD_RESET_HIGH();
    _delay_ms(250);
    GLCD_DESELECT();
}


static void lcd_spi_write(uint8_t c)
{
    GLCD_SELECT();
    SPDR = c;
    uint8_t cnt = 0;
    // wait until transmission is complete
    while (!(SPSR & (1 << SPIF)))
    {
        cnt++;
        if (cnt == 0xff)
        {
            // glcd_reset();
            break;
        }
    }
    GLCD_DESELECT();
}

static void lcd_spi_write_fast(uint8_t c)
{
    SPDR = c;

    uint8_t cnt = 0;
    // wait until transmission is complete
    while (!(SPSR & _BV(SPIF)))
    {
        cnt++;
        if (cnt == 0xff)
        {
            // if (cnt == 0) {
            // glcd_reset();
            break;
        }
    }
}

static __inline void lcd_command(uint8_t c)
{
    GLCD_DC_LOW();
    lcd_spi_write(c);
}

static __inline void lcd_data(uint8_t c)
{
    GLCD_DC_HIGH();
    lcd_spi_write(c);
}
static __inline void lcd_data_w(uint16_t c)
{
    GLCD_DC_HIGH();
    lcd_spi_write(c >> 8);
    lcd_spi_write(c & 0xff);
}


void lcd_init(void)
{
    uint8_t i;

    sbi(DDR(CONTROLLER_SS_PORT), CONTROLLER_SS_PIN);
    sbi(DDR(CONTROLLER_MOSI_PORT), CONTROLLER_MOSI_PIN);
    sbi(DDR(CONTROLLER_SCK_PORT), CONTROLLER_SCK_PIN);
    sbi(DDR(CONTROLLER_DC_PORT), CONTROLLER_DC_PIN);
    sbi(DDR(CONTROLLER_RST_PORT), CONTROLLER_RST_PIN);
    sbi(DDR(CONTROLLER_CS_PORT), CONTROLLER_CS_PIN);
    sbi(DDR(CONTROLLER_HL_PORT), CONTROLLER_HL_PIN);

    GLCD_HIGHLIGHT();
    GLCD_DESELECT();

    /*
     * Max allowed SPI clock is 4 MHz from datasheet.
     * Enable SPI, set master mode and clock rate to /4 (4MHz with F_CPU=8MHz)
     */
    SPCR = (1 << SPE) | (1 << MSTR); // SCK = FOsc / 4
    SPSR = 0;

    lcd_reset();

    lcd_command(ST7735_SWRESET);
    _delay_ms(500);
    lcd_command(ST7735_SLPOUT);
    _delay_ms(5);
    lcd_command(ST7735_PIXFMT);
    lcd_data(0x05);
    _delay_ms(5);
    lcd_command(ST7735_GAMSET);
    lcd_data(0x04);
    _delay_ms(1);
    lcd_command(ST7735_GAMRSEL);
    lcd_data(0x01);
    _delay_ms(1);
    lcd_command(ST7735_NORON);
    lcd_command(ST7735_DISSET5);
    lcd_data(0xFF);
    lcd_data(0x06);

    lcd_command(ST7735_GMCTRP1); // Positive Gamma Correction Setting
    for (i = 0; i < 15; i++)
    {
        lcd_data((uint8_t)pgm_read_byte_far(pgm_get_far_address(pGammaSet) + i));
    }
    lcd_command(ST7735_GMCTRN1); // Negative Gamma Correction Setting
    for (i = 0; i < 15; i++)
    {
        lcd_data((uint8_t)pgm_read_byte_far(pgm_get_far_address(nGammaSet) + i));
    }

    lcd_command(ST7735_FRMCTR1); // Frame Rate Control (In normal mode/Full colors)
    lcd_data(0x08);
    lcd_data(0x02);
    _delay_ms(1);
    lcd_command(ST7735_INVCTR); // display inversion
    lcd_data(0x07);
    _delay_ms(1);
    lcd_command(ST7735_PWCTR1); // Set VRH1[4:0] & VC[2:0] for VCI1 & GVDD
    lcd_data(0x0A); // VRH = 10:  GVDD = 4.30
    lcd_data(0x02); // VC = 2: VCI1 = 2.65
    _delay_ms(1);
    lcd_command(ST7735_PWCTR2); // Set BT[2:0] for AVDD & VCL & VGH & VGL
    lcd_data(0x02); // BT = 2: AVDD = 2xVCI1, VCL = -1xVCI1, VGH = 5xVCI1, VGL = -2xVCI1
    _delay_ms(1);
    lcd_command(ST7735_VMCTR1); // Set VMH[6:0] & VML[6:0] for VOMH & VCOML
    lcd_data(0x50); // VMH = 80: VCOMH voltage = 4.5
    lcd_data(0x63); // VML = 91: VCOML voltage = -0.225
    _delay_ms(1);
    lcd_command(ST7735_VCMOFS);
    lcd_data(0x00);
    _delay_ms(1);
    lcd_command(ST7735_CASET); // Set Column Address
    lcd_data_w(0x00);
    lcd_data_w(_GRAMWIDTH - 1);
    lcd_command(ST7735_RASET); // Set Page Address
    lcd_data_w(0x00);
    lcd_data_w(_GRAMHEIGH - 1);

    setScrollArea(0, 0);

    // set color space BGR
    lcd_command(ST7735_MADCTL);
    lcd_data(8); // 8 = BGR, 0 = RGB

    lcd_command(ST7735_DISPON); // display ON
    _delay_ms(1);
    lcd_command(ST7735_RAMWR); // Memory Write
    _delay_ms(1);
}

uint16_t rgb2col(uint8_t r, uint8_t g, uint8_t b)
{
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3); // rrrrrggggggbbbbb
}


void col2rgb(uint16_t col, uint8_t* r, uint8_t* g, uint8_t* b)
{
    // rrrrrggggggbbbbb
    *r = (col >> 8) & 0xF8;
    *g = ((col >> 3) & 0xFC);
    *b = (col << 3) & 0xF8;
}


void invertScreen(bool f) { lcd_command(f ? ST7735_INVON : ST7735_INVOFF); }


void setScrollArea(uint16_t tfa, uint16_t bfa)
{
    int vsa;

    tfa += __OFFSET;
    vsa = _GRAMHEIGH - tfa - bfa;
    if (vsa >= 0)
    {
        lcd_command(ST7735_VSCLDEF);
        lcd_data_w(tfa);
        lcd_data_w(vsa);
        lcd_data_w(bfa);
    }
}


static void setAddrWindow(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1)
{

    lcd_command(ST7735_CASET); // Column addr set
    lcd_data_w(x0 + LCD_DELTA_X);
    lcd_data_w(x1 + LCD_DELTA_X);

    lcd_command(ST7735_RASET); // Row addr set
    lcd_data_w(y0 + __OFFSET + LCD_DELTA_Y);
    lcd_data_w(y1 + __OFFSET + LCD_DELTA_Y);

    lcd_command(ST7735_RAMWR); // write to RAM
}


void drawPixel(uint8_t x, uint8_t y, uint16_t color)
{
    setAddrWindow(x, y, x, y);
    lcd_data_w(color);
}

// fill a rectangle
void fillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t color)
{
    if (((x + w) - 1) >= LCD_WIDTH)
        w = LCD_WIDTH - x;
    if (((y + h) - 1) >= LCD_HEIGHT)
        h = LCD_HEIGHT - y;
    drawDataStart(x, y, w, h);
    while (h-- > 0)
    {
        for (x = 0; x < w; x++)
            drawDataNextW(color);
    }
    drawDataFinish();
}

void fillScreen(uint16_t color)
{
    int px;

    drawDataStart(0x00, 0x00, _GRAMWIDTH, _GRAMHEIGH + 1); // go home
    for (px = 0; px < _GRAMWIDTH * (_GRAMHEIGH + 1); px++) //    _GRAMSIZE; px++)
    {
        drawDataNextW(color);
    }
    drawDataFinish();
}

void drawBitmap(uint8_t x, uint8_t y, uint_farptr_t bmp, uint16_t color, uint16_t bkgr)
{
    uint8_t c, w, h, i;
    uint_farptr_t p;

    p = bmp;
    w = pgm_read_byte_far(p++);
    h = pgm_read_byte_far(p++);
    drawDataStart(x, y, w, h);
    c = 0;
    while (h)
    {
        for (i = 0; i < w; i++)
        {
            if (i & 7)
                c <<= 1;
            else
                c = pgm_read_byte_far(p++);

            if (c & 0x80)
                drawDataNextW(color);
            else
                drawDataNextW(bkgr);
        }
        h--;
    }
    drawDataFinish();
}


void drawDataStart(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    setAddrWindow(x, y, x + w - 1, y + h - 1);
    GLCD_DC_HIGH(); // data
    GLCD_SELECT();
}

void drawDataFinish(void) { GLCD_DESELECT(); }

void drawDataNext(uint8_t hi, uint8_t lo)
{
    lcd_spi_write_fast(hi);
    lcd_spi_write_fast(lo);
}

void drawDataNextW(uint16_t d)
{
    lcd_spi_write_fast(d >> 8);
    lcd_spi_write_fast(d);
}

void drawBigPixel(uint8_t x, uint8_t y, uint16_t color, uint16_t bkgr)
{
    drawDataStart(x - 1, y - 1, 3, 3);
    drawDataNextW(bkgr);
    drawDataNextW(color);
    drawDataNextW(bkgr);
    drawDataNextW(color);
    drawDataNextW(color);
    drawDataNextW(color);
    drawDataNextW(bkgr);
    drawDataNextW(color);
    drawDataNextW(bkgr);
    drawDataFinish();
}


void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int16_t dx, dy;
    int16_t steep = abs(y1 - y0) > abs(x1 - x0);
    int16_t err;
    int16_t ystep;

    if (steep)
    {
        _swap_int16_t(x0, y0);
        _swap_int16_t(x1, y1);
    }

    if (x0 > x1)
    {
        _swap_int16_t(x0, x1);
        _swap_int16_t(y0, y1);
    }

    dx = x1 - x0;
    dy = abs(y1 - y0);

    err = dx / 2;

    if (y0 < y1)
    {
        ystep = 1;
    }
    else
    {
        ystep = -1;
    }

    for (; x0 <= x1; x0++)
    {
        if (steep)
        {
            drawPixel(y0, x0, color);
        }
        else
        {
            drawPixel(x0, y0, color);
        }
        err -= dy;
        if (err < 0)
        {
            y0 += ystep;
            err += dx;
        }
    }
}


void drawVerticalLine(uint8_t x, uint8_t y, uint8_t h, uint16_t color)
{
    uint8_t hi = color >> 8, lo = color;
    setAddrWindow(x, y, x, y + h);

    GLCD_DC_HIGH(); // data
    GLCD_SELECT();
    while (h-- > 0)
    {
        lcd_spi_write_fast(hi);
        lcd_spi_write_fast(lo);
    }
    GLCD_DESELECT();
}

void drawHorizontalLine(uint8_t x, uint8_t y, uint8_t w, uint16_t color)
{
    uint8_t hi = color >> 8, lo = color;
    setAddrWindow(x, y, x + w, y);

    GLCD_DC_HIGH(); // data
    GLCD_SELECT();
    while (w-- > 0)
    {
        lcd_spi_write_fast(hi);
        lcd_spi_write_fast(lo);
    }
    GLCD_DESELECT();
}


void fillCircle(uint8_t x0, uint8_t y0, uint8_t r, uint16_t color)
{
    int8_t f = 1 - r;
    int8_t ddF_x = 1;
    int8_t ddF_y = -2 * r;
    int8_t x = 0;
    int8_t y = r;

    drawVerticalLine(x0, y0 - r, r + r, color);
    while (x < y)
    {
        if (f >= 0)
        {
            y--;
            ddF_y += 2;
            f += ddF_y;
        }
        x++;

        ddF_x += 2;
        f += ddF_x;
        drawVerticalLine(x0 - x, y0 - y, y + y, color);
        drawVerticalLine(x0 + x, y0 - y, y + y, color);
        drawVerticalLine(x0 - y, y0 - x, x + x, color);
        drawVerticalLine(x0 + y, y0 - x, x + x, color);
    }
}


void drawRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t color)
{
    drawHorizontalLine(x, y, w, color);
    drawHorizontalLine(x, y + h - 1, w, color);
    y++;
    h -= 2;
    drawVerticalLine(x, y, h, color);
    drawVerticalLine(x + w - 1, y, h, color);
}
