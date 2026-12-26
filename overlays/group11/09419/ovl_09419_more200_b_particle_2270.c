/* Event scene 09419 (Geosgano, the way out): one step and the end of the roof, "s2_roof" in the log texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s2_roof_close[];

int geosgano_escape_roof_update(Slot80 *part)
{
    return RunPart(part);
}

int geosgano_escape_roof_close(Slot80 *part)
{
    effect_debug_log(g_msg_s2_roof_close, g_effect_frame);
    return FreePart(part);
}
