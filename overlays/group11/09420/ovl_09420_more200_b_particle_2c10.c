/* Event scene 09420 (Geosgano): one step and the end of the splash, "s2_splash" in the log texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s2_splash_close[];

int geosgano_splash_update(Slot80 *part)
{
    return RunPart(part);
}

int geosgano_splash_close(Slot80 *part)
{
    effect_debug_log(g_msg_s2_splash_close, g_effect_frame);
    return FreePart(part);
}
