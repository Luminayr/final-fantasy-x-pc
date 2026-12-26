#include "common.h"
#include "p8_api.h"
#include "p8_math.h"

extern u8 *g_caster_hsv_palette;
extern s32 g_hsv_fade_frames_left;

extern void op_chara_hsv(void *, void *, s32, s32, s32, s32);

void sin_death_hsv_fade_task(P8Task *task)
{
    s32 rem;
    s32 hue;
    s32 saturation;
    s32 value;

    rem = --g_hsv_fade_frames_left;
    hue = fade_level(0, 768, rem, 120);
    saturation = fade_level(0, -96, rem, 120);
    value = fade_level(0, -52, rem, 120);
    op_chara_hsv(effect_target_get_handle(-1), g_caster_hsv_palette, hue, saturation, value, 0);
    if (g_hsv_fade_frames_left <= 0) {
        effect_task_free(task);
    }
}
