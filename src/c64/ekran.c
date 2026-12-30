#include <c64/vic.h>
#include <string.h>
#include "ekran.h"
#include "font.h"

void ekran_init(void)
{
    vic_setbank(3);
    vic_setmode(VICM_TEXT_MC, EKRAN, ZNAKI);
    vic.color_border = VCOL_BLACK;
    memcpy(ZNAKI, font_chars, FONT_N * 8);
}
