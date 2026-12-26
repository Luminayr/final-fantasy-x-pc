#include "looping_particle.h"
#include "p8_api.h"
/* Effect 09705: one frame and the end of the flash, for the weapons with even numbers. */
extern int g_effect_frame;
extern char g_msg_s1_flash_close[];

int celestial_mirror_flash_update(Slot80 *part)
{
    return RunPart(part);
}

int celestial_mirror_flash_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_flash_close, g_effect_frame);
    return FreePart(part);
}
