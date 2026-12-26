#include "looping_particle.h"
#include "p8_api.h"
extern int g_effect_frame;
extern char g_msg_tida_splash_close[];

int sahagin_dive_tidus_splash_update(Slot80 *part)
{
    return RunPart(part);
}

int sahagin_dive_tidus_splash_close(Slot80 *part)
{
    FreePart(part);
    effect_debug_log(g_msg_tida_splash_close,g_effect_frame);
    return 1;
}
