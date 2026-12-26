/* Event scene 09419 (Geosgano, the way out): sets up one of the five splashes of the second part, each at its fixed
 * place and size. The fourth and the fifth are the same. */
#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern Slot80 g_s2_splash_parts[];
extern int g_effect_frame;
extern char g_msg_s2_splash_init[];

void geosgano_escape_s2_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s2_splash_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, ESCAPE_PARTICLE_SPLASH);
    if (part - g_s2_splash_parts == 0) {
        SetPartPosition(part, 10.0f, -14.99999142f, 73.0f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.01549699996f);
    } else if (part - g_s2_splash_parts == 1) {
        SetPartPosition(part, 4.0f, -14.99999142f, 54.0f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.02749699913f);
    } else if (part - g_s2_splash_parts == 2) {
        SetPartPosition(part, -3.900002003f, -15.09998035f, 9.599928856f);
        SetPartAngles(part, 0, -0x5000, 0);
        SetPartScale(part, 0.03449700028f);
    } else if (part - g_s2_splash_parts == 3) {
        SetPartPosition(part, 11.09999466f, -15.09998035f, 20.29986572f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.03749699891f);
    } else if (part - g_s2_splash_parts == 4) {
        SetPartPosition(part, 11.09999466f, -15.09998035f, 20.29986572f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.03749699891f);
    }
}
