/* Event scene 09420 (Geosgano): one step and the end of the second "absorb" effect, "s3_absorb2" in the log texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s3_absorb2_close[];

int geosgano_absorb2_update(Slot80 *part)
{
    return RunPart(part);
}

int geosgano_absorb2_close(Slot80 *part)
{
    effect_debug_log(g_msg_s3_absorb2_close, g_effect_frame);
    return FreePart(part);
}
