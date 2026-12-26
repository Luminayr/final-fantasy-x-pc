/* Event scene 09420 (Geosgano): one step and the end of the particle that the log texts call "s1_nuki". */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s1_nuki_close[];

int geosgano_nuki_update(Slot80 *part)
{
    return RunPart(part);
}

int geosgano_nuki_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_nuki_close, g_effect_frame);
    return FreePart(part);
}
