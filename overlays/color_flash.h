#ifndef FFX_COLOR_FLASH_H
#define FFX_COLOR_FLASH_H

#include "color_track.h"

/* A flash in one shade of grey whose alpha goes from fromAlpha to toAlpha. */
static inline void set_flash(ColorTrack *flash, int grey, int fromAlpha, int toAlpha, int delay)
{
    flash->start[3] = fromAlpha;
    flash->start[2] = grey;
    flash->start[1] = grey;
    flash->start[0] = grey;
    flash->end[0] = grey;
    flash->end[1] = grey;
    flash->end[2] = grey;
    flash->end[3] = toAlpha;
    flash->delay = delay;
    flash->blend = 0x48;
    flash->fix = 0;
}

#endif
