#include "config.h"

#include <util/delay.h>
#include <string.h>

#include "sd/diskio.h"
#include "sd/pff.h"
#include "wav.h"
#include "lstdio.h"
#include "ui.h"
#include "keyb.h"
#include "text.h"


#define MAX_FILES        120

typedef struct {
    uint8_t attrib;
    uint8_t filename[13];
} FBUFF;


FRESULT fsPresent;
    FATFS fs;


FBUFF    scr_Buff[MAX_FILES];   // массив имен файлов в текущей директории
char     cur_Path[260];         // текущий каталог

uint16_t top_File;              // номер верхнего отображаемого файла
uint16_t sel_File;              // номер файла под курсором
uint16_t num_Files;             // количество элементов в scr_Buff
uint8_t  scr_Height;            // количество "текстовых" строк на экране


void init_ui(void)
{
    lxputs(FSTR("-miniSD.."));
    fsPresent = pf_mount(&fs);
    if (fsPresent == FR_OK)
    {
        lxputs(pgm_get_far_address(szOk));
    } else {
        lxprintf(FSTR("err:%u\n"), fsPresent);
        //lxputs(pgm_get_far_address(szBad));
    }
}


//char szRetOp[] = {"<exit>"};

void uiHideCursor(void)
{
    drawFilename(scr_Buff[sel_File].filename, getFontWidth(), (sel_File-top_File)*getFontHeight(), BRW_COLTEXT, BRW_COLBKGR);
}

void uiShowCursor(void)
{
    drawFilename(scr_Buff[sel_File].filename, getFontWidth(), (sel_File-top_File)*getFontHeight(), BRW_SELTEXT, BRW_SELBKGR);
}


/*
Заполняет массив именами файлов
на выходе:
    return - количество считанных в буфер файлов
*/
uint16_t uiReadDir(char* path, FBUFF* p)
{
    DIR dir;
    FRESULT res;
    FILINFO fno;
    uint16_t i;

    res = pf_opendir(&dir, path);
    if (res != FR_OK)
        return 0;
    for (i=0; i<MAX_FILES; i++)
    {
        res = pf_readdir(&dir, &fno);
        if (res != FR_OK || fno.fname[0] == 0)
            break;
        if (!(fno.fattrib & AM_DIR))
        {
            strlwr((char *) fno.fname);
        }
        p->attrib = fno.fattrib;
        memcpy(p->filename, fno.fname, 13);
        p++;
    }
    return i;
}


void uiReDraw(void)
{
    uint8_t i;
    uint8_t x, y;

    x = getFontWidth();
    y = 0;
    for (i = top_File; i < (top_File+scr_Height); i++)
    {
        if (i >= num_Files)
            break;
        drawFilename(scr_Buff[i].filename, x, y, BRW_COLTEXT, BRW_COLBKGR);
        y += getFontHeight();
    }
    uiShowCursor();
}

/*
  Отображает текущую директорию
*/
void uiShow(void)
{
    FBUFF *p = &scr_Buff[0];

    // добавляем "файл" возврата в пред. каталог
    if (strlen(cur_Path))
    {
        strcpy((char *) p->filename, "..");
    } else {
        strcpy((char *) p->filename, "<exit>");
    }
    p->attrib = AM_DIR;
    p++;

    top_File = 0;
    sel_File = 0;
    num_Files = 1;
    num_Files += uiReadDir(cur_Path, p);

    // выводим их на экран
    fillScreen(BRW_COLBKGR);
    uiReDraw();
}



/*
  перемещение курсора вверх
*/
void uiCursorUp(void)
{
    if (sel_File == 0)
        return;
    if (sel_File > top_File)
    {
        // просто перерисовываем курсор
        uiHideCursor();
        sel_File--;
        uiShowCursor();
    } else {
        if (top_File > 0)
        {
            top_File--;
            sel_File--;
            uiReDraw();
        } else {
            // ничего не делаем
        }

    }
}

void uiCursorPgUp(void)
{
    if (sel_File == 0)
        return;
    if (top_File == 0)
    {
        // просто перерисовываем курсор
        uiHideCursor();
        sel_File = 0;
        uiShowCursor();
    } else {
        if (sel_File >= scr_Height)
            sel_File -= scr_Height;
        else
            sel_File = 0;
        top_File = sel_File;
        uiReDraw();
    }
}

/*
  перемещение курсора вниз
*/
void uiCursorDown(void)
{
    if (sel_File+1 >= num_Files)
        return;
    if (sel_File+1 < top_File+scr_Height)
    {
        // просто перерисовываем курсор
        uiHideCursor();
        sel_File++;
        uiShowCursor();
    } else {
        if (top_File+scr_Height < num_Files)
        {
            top_File++;
            sel_File++;
            uiReDraw();
        } else {
            // ничего не делаем
        }
    }
}
void uiCursorPgDown(void)
{
    uint16_t sel_New;

    if (sel_File+1 >= num_Files)
        return;
    sel_New = sel_File + scr_Height;
    if (sel_New >= num_Files)
        sel_New = num_Files-1;
    if (sel_New >= top_File+scr_Height)
    {
        sel_File = sel_New;
        top_File = sel_File - scr_Height + 1;
        uiReDraw();
    } else {
        // просто перерисовываем курсор
        uiHideCursor();
        sel_File = sel_New;
        uiShowCursor();
    }
}


bool uiBrowser(uint8_t fname[])
{
    char *p;
    uint8_t i;
    uint8_t ch;

    if (fsPresent != FR_OK)
        return 0;

    selectFont(FONT_8x12);
    cur_Path[0] = '\0';
    top_File = 0;
    sel_File = 0;
    num_Files= 0;
    scr_Height = LCD_HEIGHT / getFontHeight();
    fname[0] = 0;
    uiShow();                          // вводим текущий каталог
    while (1)
    {
        switch (keyHit())
        {
            case KEY_UP:
                    while (keyUp())
                    {
                        uiCursorUp();
                        _delay_ms(180);
                    }
                    break;
            case KEY_DOWN:
                    while (keyDown())
                    {

                        uiCursorDown();
                        _delay_ms(180);
                    }
                    break;
            case KEY_LEFT:
                    while (keyHit());
                    uiCursorPgUp();
                    break;
            case KEY_RIGHT:
                    while (keyHit());
                    uiCursorPgDown();
                    break;
            case KEY_ENTER:
                    p = (char *) &scr_Buff[sel_File].filename;
                    ch = keyGet();
                    if (ch == KEY_ENTER)
                    {
                        if (scr_Buff[sel_File].attrib & AM_DIR)
                        {
                            // меняем каталог
                            if (strcmp("<exit>", p) == 0)
                                return 0;
                            if (strcmp("..", p) == 0)
                            {
                                // переход на уровень назад
                                i = strlen(cur_Path);
                                while (--i > 0 && cur_Path[i] != '/');
                                cur_Path[i] = 0;
                                uiShow();
                            } else {
                                // переход в подкаталог
                                i = strlen(cur_Path);
                                cur_Path[i] = '/';
                                strcpy(cur_Path+i+1, p);
                                uiShow();
                            }
                        } else {
                            // возвращаем имя файла
                            strcpy((char*) fname, cur_Path);
                            strcat((char *)fname, "/");
                            strcat((char *)fname, p);
                            return 1;
                        }

                    } else if (ch == KEY_LENTER) {
                        // проигрываем файл
                        uiHideCursor();
                        drawMessageBox((uint8_t *) "play", (uint8_t *) p, COLOR_WHITE, COLOR_LIGHTCYAN, COLOR_MAGENTA);
                        strcpy((char*) fname, cur_Path);
                        strcat((char *)fname, "/");
                        strcat((char *)fname, p);
                        while (keyHit());
                        wav_play((char *) fname);
                        fillScreen(BRW_COLBKGR);
                        uiReDraw();
                    }
                    break;
        } // switch
    }
}

