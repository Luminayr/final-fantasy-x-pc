#include "looping_particle.h"
#include "p8_api.h"
/* Effect 09709: the end of the waves behind the swimming Tidus ("swimmove"). */
extern int g_effect_frame;
extern char g_msg_s1_swimmove_close[];

int macalania_spring2_swimmove_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_swimmove_close, g_effect_frame);
    return FreePart(part);
}
