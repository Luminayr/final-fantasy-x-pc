/* Shared: the white flash with which the rain starts, after 24 frames, 30 long. */
#include "color_track.h"
#include "common.h"

#include "types/Ovl09436Work.h"

extern Ovl09436Work *g_scene_work;

extern void effect_color_flash_start(void *, int);

void energy_rain_flash_start(void)
{
    ColorTrack *track = &g_scene_work->flash;

    track->start[3] = 0x80;
    track->start[2] = 0xFF;
    track->start[1] = 0xFF;
    track->start[0] = 0xFF;
    track->end[0] = 0xFF;
    track->end[1] = 0xFF;
    track->end[2] = 0xFF;
    track->end[3] = 0;
    track->delay = 0x18;
    track->blend = 0x48;
    track->fix = 0;
    effect_color_flash_start(track, 0x1E);
}
