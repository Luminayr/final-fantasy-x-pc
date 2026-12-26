#include "looping_particle.h"
#include "p8_api.h"
/* Effect 09709: one frame and the end of the splash at a fixed place ("splash_rise"). */
extern int g_effect_frame;
extern char g_msg_s1_splash_rise_close[];

int macalania_spring2_rise_splash_update(Slot80 *part)
{
    return RunPart(part);
}

int macalania_spring2_rise_splash_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_splash_rise_close, g_effect_frame);
    return FreePart(part);
}
