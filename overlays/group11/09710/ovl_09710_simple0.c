#include "looping_particle.h"
#include "p8_api.h"

extern char g_msg_s1_hamon_close[];
extern int g_effect_frame;

int macalania_spring3_s1_ripple_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_hamon_close, g_effect_frame);
    return FreePart(part);
}
