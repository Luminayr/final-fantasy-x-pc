/* Effect 09584: one step and the end of the part "tame". */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s1_tame_close[];

int seymour_pyrefly_charge_update(Slot80 *part)
{
    return RunPart(part);
}

int seymour_pyrefly_charge_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_tame_close, g_effect_frame);
    return FreePart(part);
}
