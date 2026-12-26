#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s2_yuna_hand_close[];

int macalania_spring3_yuna_hand_update(Slot80 *part)
{
    return RunPart(part);
}

int macalania_spring3_yuna_hand_close(Slot80 *part)
{
    effect_debug_log(g_msg_s2_yuna_hand_close, g_effect_frame);
    return FreePart(part);
}
