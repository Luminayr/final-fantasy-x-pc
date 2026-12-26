/* Event scene 09420 (Geosgano): one step and the end of the crash, "s0_crash" in the log texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s0_crash_close[];

int geosgano_crash_update(Slot80 *part)
{
    return RunPart(part);
}

int geosgano_crash_close(Slot80 *part)
{
    effect_debug_log(g_msg_s0_crash_close, g_effect_frame);
    return FreePart(part);
}
