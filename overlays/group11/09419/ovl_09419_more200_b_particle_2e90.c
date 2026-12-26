/* Event scene 09419 (Geosgano, the way out): the end of the bubbles, "s0_bubble" in the log texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s0_bubble_close[];

int geosgano_escape_s0_bubble_close(Slot80 *part)
{
    effect_debug_log(g_msg_s0_bubble_close, g_effect_frame);
    return FreePart(part);
}
