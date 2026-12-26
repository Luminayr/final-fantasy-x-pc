#include "looping_particle.h"
#include "p8_api.h"
extern int g_effect_frame;
extern char g_msg_rock_close[];

int sahagin_eaten_rock_update(Slot80 *part)
{
    return RunPart(part);
}

int sahagin_eaten_rock_close(Slot80 *part)
{
    effect_debug_log(g_msg_rock_close,g_effect_frame);
    return FreePart(part);
}
