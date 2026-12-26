#include "looping_particle.h"
#include "p8_api.h"
/* Effect 09705: one frame and the end of the second sparkle ("kirakira2"), for the weapons with odd numbers. */
extern int g_effect_frame;
extern char g_msg_s1_kirakira2_close[];

int celestial_mirror_sparkle2_update(Slot80 *part)
{
    return RunPart(part);
}

int celestial_mirror_sparkle2_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_kirakira2_close, g_effect_frame);
    return FreePart(part);
}
