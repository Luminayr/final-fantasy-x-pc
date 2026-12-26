#include "looping_particle.h"
#include "p8_api.h"

extern char g_msg_s1_dive_close[];
extern int g_effect_frame;

int macalania_spring1_dive_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_dive_close, g_effect_frame);
    return FreePart(part);
}
