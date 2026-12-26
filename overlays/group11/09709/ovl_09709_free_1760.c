#include "looping_particle.h"
#include "p8_api.h"
/* Effect 09709: the end of the ripple around the swimming Tidus ("swim"). */
extern int g_effect_frame;
extern char g_msg_s1_swim_close[];

int macalania_spring2_swim_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_swim_close, g_effect_frame);
    return FreePart(part);
}
