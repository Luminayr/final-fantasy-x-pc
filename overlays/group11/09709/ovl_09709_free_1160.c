#include "looping_particle.h"
#include "p8_api.h"
/* Effect 09709: the end of the light ripple at Tidus ("hamonlight"). */
extern int g_effect_frame;
extern char g_msg_s1_hamonlight_close[];

int macalania_spring2_ripple_light_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_hamonlight_close, g_effect_frame);
    return FreePart(part);
}
