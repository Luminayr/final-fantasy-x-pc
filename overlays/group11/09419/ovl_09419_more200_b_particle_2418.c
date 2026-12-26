/* Event scene 09419 (Geosgano, the way out): one step and the end of the smoke at the roof, "s2_smoke" in the log
 * texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s2_smoke_close[];

int geosgano_escape_s2_smoke_update(Slot80 *part)
{
    return RunPart(part);
}

int geosgano_escape_s2_smoke_close(Slot80 *part)
{
    effect_debug_log(g_msg_s2_smoke_close, g_effect_frame);
    return FreePart(part);
}
