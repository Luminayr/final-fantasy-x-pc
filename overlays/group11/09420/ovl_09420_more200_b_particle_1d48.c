/* Event scene 09420 (Geosgano): the end of the "absorb" effect, "s3_absorb" in the log texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s3_absorb_close[];

int geosgano_absorb_close(Slot80 *part)
{
    effect_debug_log(g_msg_s3_absorb_close, g_effect_frame);
    return FreePart(part);
}
