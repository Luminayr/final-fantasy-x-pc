#include "looping_particle.h"
#include "p8_api.h"
/* Effect 09705: one frame and the end of the light ("hikari"), for the weapons with even numbers. */
extern int g_effect_frame;
extern char g_msg_s1_hikari_close[];

int celestial_mirror_light_update(Slot80 *part)
{
    return RunPart(part);
}

int celestial_mirror_light_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_hikari_close, g_effect_frame);
    return FreePart(part);
}
