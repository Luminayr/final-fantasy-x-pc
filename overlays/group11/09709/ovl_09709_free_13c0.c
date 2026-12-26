#include "looping_particle.h"
#include "p8_api.h"
/* Effect 09709: the end of a ripple at Yuna or Tidus ("hamon"). */
extern int g_effect_frame;
extern char g_msg_s1_hamon_close[];

int macalania_spring2_ripple_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_hamon_close, g_effect_frame);
    return FreePart(part);
}
