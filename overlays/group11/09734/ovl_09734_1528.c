/* Effect 09734 (Candle of Life): end of the fade; the function that it calls is empty. */
#include "common.h"

extern void doom_fade_end_stub(void);

int doom_fade_end(void)
{
    doom_fade_end_stub();
    return 1;
}
