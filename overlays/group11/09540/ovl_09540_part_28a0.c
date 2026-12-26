#include "looping_particle.h"
#include "p8_api.h"
/* Overlay 09540: particle update and cleanup callbacks. */
extern int g_effect_frame;
extern char g_msg_s1_smk_fall_close[];

int kilika_port_smoke_fall_update(Slot80 *part)
{
    return RunPart(part);
}

int kilika_port_smoke_fall_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_smk_fall_close, g_effect_frame);
    return FreePart(part);
}
