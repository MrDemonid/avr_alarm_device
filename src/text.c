#include "config.h"
#include "text.h"
#include "fonts.h"
#include "lcd.h"
#include "lstdio.h"


#define TAB_SIZE 2

// цвета для отрисовки
#define TTY_COLTEXT COLOR_WHITE
#define TTY_COLBKGR COLOR_BLUE

uint8_t tx, ty; // координаты курсора


font_config_t font_current;


void setFont(uint_farptr_t font_table, uint8_t width, uint8_t height, uint8_t start_char, uint8_t end_char,
             font_table_type_t type)
{
    // Supports variable width fonts
    font_current.font_table = font_table;
    font_current.width = width;
    font_current.height = height;
    font_current.start_char = start_char;
    font_current.end_char = end_char;
    font_current.table_type = type;
}


uint8_t fillCharXY(uint8_t x, uint8_t y, uint8_t c, uint16_t color, uint16_t background)
{
    uint8_t i, j, bit;
    uint8_t dat;
    uint_farptr_t ptr;

    if (c < font_current.start_char || c > font_current.end_char)
        c = font_current.start_char;

    if (font_current.table_type == BITSTD)
    {
        ptr = font_current.font_table + ((c - font_current.start_char) * font_current.height);
        drawDataStart(x, y, font_current.width, font_current.height);
        for (j = 0; j < font_current.height; j++)
        {
            if (y + j >= LCD_HEIGHT)
                break;
            dat = pgm_read_byte_far(ptr++);
            for (i = 0; i < font_current.width; i++)
            {
                if (x + i >= LCD_WIDTH)
                    break;
                if (dat & 0x80)
                    drawDataNextW(color);
                else
                    drawDataNextW(background);
                dat <<= 1;
            }
        }
        drawDataFinish();
        return font_current.width;
    }
    else if (font_current.table_type == STANG)
    { // TODO !!!! use handler here !!!!!!!!!!!!!!!!
        // Font table in Pascal Stang format (single byte height with with no width specifier)
        // Maximum height of 8 bits only

        drawDataStart(x, y, font_current.width, font_current.height);

        for (j = 0; j < font_current.height; j++)
        {
            for (i = 0; i < font_current.width; i++)
            {
                ptr = font_current.font_table + ((c - font_current.start_char) * (font_current.width)) + i;
                dat = pgm_read_byte_far(ptr);
                // Set pixel color for each bit of the column (8-bits)
                if (x + i >= LCD_WIDTH || y + j >= LCD_HEIGHT)
                    return 0;
                if (dat & (1 << j))
                    drawDataNext(color >> 8, color);
                else
                    drawDataNext(background >> 8, background);
            }
        }
        drawDataFinish();
        // Always return how many pixels of width were written. Here for "stang" format fonts, it is always fixed
        return font_current.width;
    }
    else if (font_current.table_type == MIKRO)
    {
        /* Font table in MikroElecktronica format
           - multi row fonts allowed (more than 8 pixels high)
           - variable width fonts allowed
           a complete column is written before moving to the next */

        uint8_t var_width;
        uint8_t bytes_high;
        uint8_t bytes_per_char;

        if (font_current.height & 7)
            bytes_high = font_current.height / 8 + 1;
        else
            bytes_high = font_current.height / 8;

        bytes_per_char = font_current.width * bytes_high + 1; // The +1 is the width byte at the start
        ptr = font_current.font_table + (c - font_current.start_char) * bytes_per_char;
        // The first byte per character is always the width of the character
        var_width = pgm_read_byte_far(ptr);
        ptr++;
        if (x + var_width >= LCD_WIDTH || y + font_current.height >= LCD_HEIGHT)
            return 0;
        drawDataStart(x, y, var_width, bytes_high * 8);
        for (j = 0; j < bytes_high; j++)
        {
            for (bit = 0; bit < 8; bit++)
            {
                // We should not write if the y bit exceeds font height
                if ((j * 8 + bit) >= font_current.height)
                    break;

                for (i = 0; i < var_width; i++)
                {

                    dat = pgm_read_byte_far(ptr + i * bytes_high + j);
                    if (dat & (1 << bit))
                        drawDataNext(color >> 8, color);
                    else
                        drawDataNext(background >> 8, background);
                }
            }
        }
        drawDataFinish();
        return var_width;
    }
    else
    {
        // Don't recognise the font table
        return 0;
    }
}


uint8_t getCharWidth(uint8_t ch)
{
    uint8_t bytes_high;
    uint8_t bytes_per_char;
    uint_farptr_t p;

    if (ch < font_current.start_char || ch > font_current.end_char)
        return 0;
    if (font_current.table_type == BITSTD)
    {
        return getFontWidth();
    }
    else if (font_current.table_type == STANG)
    {
        return getFontWidth();
    }
    else if (font_current.table_type == MIKRO)
    {
        if (font_current.height & 7)
            bytes_high = font_current.height / 8 + 1;
        else
            bytes_high = font_current.height / 8;

        bytes_per_char = font_current.width * bytes_high + 1; // The +1 is the width byte at the start
        p = font_current.font_table + (ch - font_current.start_char) * bytes_per_char;
        // The first byte per character is always the width of the character
        return pgm_read_byte_far(p);
    }
    return 0;
}

uint8_t getStringWidth(const uint8_t* str)
{
    const uint8_t* t = str;
    uint16_t len = 0;

    while (*t)
    {
        len += getCharWidth(*t);
        t++;
        if (len > 128)
        {
            len = 128;
            break;
        }
    }
    return len;
}


void drawString(const uint8_t* str, uint8_t x, uint8_t y, uint16_t color, uint16_t background)
{
    uint8_t ch;

    while ((ch = *str++) != 0)
    {
        fillCharXY(x, y, ch, color, background);
        x += getCharWidth(ch);
    }
}

void drawTempr(const uint8_t* str, uint8_t x, uint8_t y, uint16_t color, uint16_t background)
{
    uint8_t ch;

    while ((ch = *str++) != 0)
    {
        fillCharXY(x, y, ch, color, background);
        x += getCharWidth(ch);
        fillRect(x, y, 3, getFontHeight(), background);
        x += 3;
    }
}

void drawFilename(const uint8_t* str, uint8_t x, uint8_t y, uint16_t color, uint16_t background)
{
    uint8_t ch, t;

    t = getFontWidth() * 12;
    while ((ch = *str++) != 0)
    {
        fillCharXY(x, y, ch, color, background);
        x += getFontWidth();
        t -= getFontWidth();
    }
    if (t)
    {
        fillRect(x, y, t, getFontHeight(), background);
    }
}

void drawMessageBox(const uint8_t* title, const uint8_t* str, uint16_t tcol, uint16_t bcol, uint16_t background)
{
    uint8_t w, h;
    uint8_t x, y;

    selectFont(FONT_8x12);

    w = getStringWidth(str) + getFontWidth();
    h = getFontHeight() * 2;
    if (title)
    {
        h += getFontHeight();
    }
    x = (LCD_WIDTH - w) / 2;
    y = (LCD_HEIGHT - h) / 2;

    fillRect(x, y, w, h, background);
    drawRect(x - 1, y - 1, w + 2, h + 2, bcol);
    if (title)
    {
        fillRect(x, y, w, getFontHeight(), bcol);
        drawString(title, (LCD_WIDTH - getStringWidth(title)) / 2, y, background, bcol);
        y += getFontHeight();
    }
    drawString(str, x + getFontWidth() / 2, y + getFontHeight() / 2, tcol, background);
}


void putTTY(uint8_t c)
{
    switch (c)
    {
    case 0x0B:
        tx = 0;
        ty = 80;
        break;
    case 0x0C:
        tx = 0;
        ty = 0;
        break;
    case 0x0A:
        if (ty < LCD_HEIGHT)
            ty += getFontHeight();
        break;
    case 0x0D:
        tx = 0;
        break;
    case 0x09:
        for (uint8_t i = 0; i < TAB_SIZE; i++)
        {
            putTTY(' ');
        }
        break;
    default:
        if ((ty + getFontHeight() <= LCD_HEIGHT) && (tx + getFontWidth() <= LCD_WIDTH))
        {
            fillCharXY(tx, ty, c, TTY_COLTEXT, TTY_COLBKGR);
            tx += getFontWidth();
        }
        if (tx + getFontWidth() >= LCD_WIDTH)
        {
            putTTY(0x0A);
            putTTY(0x0D);
        }
        break;
    }
}

void ttyInit(void)
{
    ldev_out(putTTY);
    selectFont(FONT_8x12);
    ttyCls();
}


void ttyCls(void)
{
    tx = 0;
    ty = 0;
    fillScreen(TTY_COLBKGR);
}
