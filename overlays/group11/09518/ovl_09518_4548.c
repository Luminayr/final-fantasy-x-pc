/* The same in 58 overlays (units.json lists them), here for 09518 (Gaze): one frame of a flash of the screen. After
 * its delay the colour goes evenly from start to end, stays for `hold` frames, and the task ends. */
#include "color_track.h"

#include "p8_types.h"
#include "p8_api.h"

extern void *op_flash_ot(u8 *p, unsigned int col, u8 a2, u8 a3);

void effect_color_flash_task(P8Task *task)
{
    ColorTrack *track = task->arg.work;
    u8 color[4];
    u32 packed;

    if (track->delay > 0) {
        track->delay--;
        return;
    }
    if (track->remaining == 0) {
        if (track->hold == 0) {
            effect_task_free(task);
            return;
        }
        track->hold--;
    } else {
        track->remaining--;
    }
    color[0] = (track->start[0] * track->remaining + track->end[0] * (track->duration - track->remaining)) / track->duration;
    color[1] = (track->start[1] * track->remaining + track->end[1] * (track->duration - track->remaining)) / track->duration;
    color[2] = (track->start[2] * track->remaining + track->end[2] * (track->duration - track->remaining)) / track->duration;
    color[3] = (track->start[3] * track->remaining + track->end[3] * (track->duration - track->remaining)) / track->duration;
    __builtin_memcpy(&packed, color, sizeof(packed));
    op_flash_ot(track->packet, packed, track->blend, track->fix);
}
