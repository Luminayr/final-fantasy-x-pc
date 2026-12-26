#include "looping_particle.h"
#include "p8_api.h"
extern int g_effect_frame;
extern char g_msg_landsplash_close[];

int sahagin_dive_landsplash_update(Slot80 *part)
{
    return RunPart(part);
}

int sahagin_dive_landsplash_close(Slot80 *part)
{
    FreePart(part);
    effect_debug_log(g_msg_landsplash_close,g_effect_frame);
    return 1;
}
