/* Event scene 09419 (Geosgano, the way out): one step and the end of a ripple of the second part, "s2_hamon" in the
 * log texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s2_hamon_close[];

int geosgano_escape_s2_ripple_update(Slot80 *part)
{
    return RunPart(part);
}

int geosgano_escape_s2_ripple_close(Slot80 *part)
{
    effect_debug_log(g_msg_s2_hamon_close, g_effect_frame);
    return FreePart(part);
}
