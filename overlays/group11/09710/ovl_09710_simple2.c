#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s1_splash_dive_close[];

int macalania_spring3_dive_splash_update(Slot80 *part)
{
    return RunPart(part);
}

int macalania_spring3_dive_splash_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_splash_dive_close, g_effect_frame);
    return FreePart(part);
}
