#include "fonts.h"

#include <avr/pgmspace.h>

#include "fonts/8x9.h"
#include "fonts/8x12.h"
#include "fonts/12x18.h"
#include "fonts/27x45.h"

#include "text.h"


void selectFont(uint8_t font)
{
    switch (font)
    {
        case FONT_8x9:
                setFont(pgm_get_far_address(Fnt8x9), 7, 9, 32, 57, BITSTD);
                break;
        case FONT_12x18:
                setFont(pgm_get_far_address(Fnt12x18), 12, 18, 46, 62, MIKRO);
                break;
        case FONT_27x45:
                setFont(pgm_get_far_address(Fnt27x45), 27, 45, 45, 57, MIKRO);
                break;
        case FONT_8x12:
        default:
                setFont(pgm_get_far_address(Fnt8x12), 8, 12, 32, 0xff, BITSTD);
                break;
    }
}
