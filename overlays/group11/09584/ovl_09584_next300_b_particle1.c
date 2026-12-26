/* Effect 09584: one step and the end of a "seymour" part. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s1_seymour_close[];

int seymour_pyrefly_seymour_update(Slot80 *part)
{
    return RunPart(part);
}

int seymour_pyrefly_seymour_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_seymour_close, g_effect_frame);
    return FreePart(part);
}
