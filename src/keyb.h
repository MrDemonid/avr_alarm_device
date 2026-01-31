#pragma once

#include <stdbool.h>
#include <avr/io.h>


#define KEY_DELAY       30        // задержка в ms для устранения дребезга контактов
/*
  возвращаемые функцией key_Get() результаты
*/
#define KEY_UP          1
#define KEY_DOWN        2
#define KEY_LEFT        3
#define KEY_RIGHT       4
#define KEY_ENTER       5
// нажатие более 1 секунды
#define KEY_LUP         6
#define KEY_LDOWN       7
#define KEY_LLEFT       8
#define KEY_LRIGHT      9
#define KEY_LENTER      10

// пины кнопок
#define KEY_PIN_UP      7
#define KEY_PIN_DOWN    6
#define KEY_PIN_LEFT    5
#define KEY_PIN_RIGHT   3
#define KEY_PIN_ENTER   4


/*
  инициализация клавиатуры
*/
void keyInit(void);
/*
  ждет нажатия любой клавиши и возвращает ее код.
*/
char keyGet(void);

/*
  возвращает код нажатой клавиши или 0, если ничего не нажато
*/
char keyHit(void);

/*
  пауза для исключения дребезга контактов кнопок
*/
void keyDelay(void);

/*
  определения нажатия кнопок
*/


static __inline __attribute__((unused)) bool keyUp()
{
    return (PINA & _BV(KEY_PIN_UP)) == 0;
}

static __inline bool __attribute__((unused)) keyDown(void)
{
    return (PINA & _BV(KEY_PIN_DOWN)) == 0;
}

static __inline bool __attribute__((unused)) keyLeft(void)
{
    return (PINA & _BV(KEY_PIN_LEFT)) == 0;
}

static __inline bool __attribute__((unused)) keyRight(void)
{
    return (PINA & _BV(KEY_PIN_RIGHT)) == 0;
}

static __inline bool __attribute__((unused)) keyEnter(void)
{
    return (PINA & _BV(KEY_PIN_ENTER)) == 0;
}
