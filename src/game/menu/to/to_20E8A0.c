/* tu_236 0x20e8a0-0x20ec90: medium; ~TODapsInit (config/tu_map.tsv) */
/* Text buffer for debug output on the screen. The battle debug status, the debug pages of the two shops, the frame loop
 * of the effects and the language reload write positions, strings and formatted text into it. The function that would
 * draw the buffer is not called; the frame function TODapsDraw only empties it. */
#include "common.h"
#include "ffx/menu_queue.h"
#include "ffx/menu_to_ext.h"
#include "ffx/menu_caption.h"
#include "ffx/menu_track.h"
#include "ffx/menu_popup.h"
#include "ffx/menu_screens.h"

/* Codes in the buffer besides the characters */
enum { DAPS_LOCATE = 8 /* and two digits to the base 100 each for x and y */, DAPS_TAB = 9, DAPS_NEWLINE = 10 };

/* The end of the buffer is kept free */
enum { DAPS_BUF_SIZE = 0x800, DAPS_BUF_LIMIT = 0x7C0 };

enum { DAPS_CHAR_W = 12, DAPS_LINE_H = 14, DAPS_TAB_COLUMNS = 4 };

void TODapsInit(void)
{
    memset(g_TODapsBuf, 0, DAPS_BUF_SIZE);
    g_TODapsBufPos = 0;
    g_TODapsPosX = 10;
    g_TODapsPosY = 10;
}

void TODapsSetPos(int x, int y)
{
    if (g_TODapsBufPos < DAPS_BUF_LIMIT) {
        g_TODapsBuf[g_TODapsBufPos++] = DAPS_LOCATE;
        g_TODapsBuf[g_TODapsBufPos++] = x / 100;
        g_TODapsBuf[g_TODapsBufPos++] = x % 100;
        g_TODapsBuf[g_TODapsBufPos++] = y / 100;
        g_TODapsBuf[g_TODapsBufPos++] = y % 100;
    }
}

void TODapsString(char *text)
{
    int length = strlen(text);

    if (length != 0 && g_TODapsBufPos + length < DAPS_BUF_LIMIT) {
        strcpy(g_TODapsBuf + g_TODapsBufPos, text);
        g_TODapsBufPos += length;
    }
}

void TODapsInteger(int value)
{
    char buf[0x20];

    sprintf(buf, g_TODapsIntegerFmt, value);
    TODapsString(buf);
}

void TODapsPrintf(char *fmt, ...)
{
    char buf[256];
    va_list ap;

    R4_VA_START(ap, fmt);
    vsprintf(buf, fmt, ap);
    TODapsString(buf);
}

void TODapsMakePkt(void)
{
    char ch;
    int x = g_TODapsPosX;
    int y = g_TODapsPosY;
    s16 column = 0;
    char *text;

    TOMkpSetEnvSubFont();
    if (Sg_GetDispMode() != 4) {
        TOMakePktScissor(0, 0, MENU_SCREEN_W - 1, MENU_SCREEN_H - 1);
    } else {
        TOMakePktScissor(0, 0, 0x27F, 0x19F);
    }
    text = g_TODapsBuf;
    while (*text != 0) {
        switch (*text) {
        case DAPS_LOCATE:
            text++;
            g_TODapsPosX = *text++ * 100;
            g_TODapsPosX += *text++;
            x = g_TODapsPosX;
            column = 0;
            g_TODapsPosY = *text++ * 100;
            g_TODapsPosY += *text++;
            y = g_TODapsPosY;
            break;
        case DAPS_TAB:
            column = (column + DAPS_TAB_COLUMNS) / DAPS_TAB_COLUMNS * DAPS_TAB_COLUMNS;
            x = g_TODapsPosX + column * DAPS_CHAR_W;
            text++;
            break;
        case DAPS_NEWLINE:
            x = g_TODapsPosX;
            y += DAPS_LINE_H;
            column = 0;
            text++;
            break;
        default:
            if (*text >= ' ' && *text <= '~') {
                if (*text >= 'a' && *text <= 'z') {
                    ch = *text - ('a' - 'A');
                } else {
                    ch = *text;
                }
                TOMkpFontM_ASCII(&ch, x, y);
                x += DAPS_CHAR_W;
            }
            column++;
            text++;
            break;
        }
    }
}

void TODapsDraw(void)
{
    TODapsInit();
}
