/* Event scene 09420 (Geosgano): the end of a swim splash, "s3_swimsplash" in the log texts. */
#include "looping_particle.h"
#include "p8_api.h"

extern int g_effect_frame;
extern char g_msg_s3_swimsplash_close[];

int geosgano_swimsplash_close(Slot80 *part)
{
    effect_debug_log(g_msg_s3_swimsplash_close, g_effect_frame);
    return FreePart(part);
}
