/* Event scene 09415 (Sahagin dive): sets up one of three splashes at its fixed place. The place in the array decides
 * which one it is; the third is a little larger. */
#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern Slot80 g_landsplash_parts[];
extern char g_msg_landsplash_init[];

int sahagin_dive_landsplash_init(Slot80 *part)
{
    int index = part - g_landsplash_parts;

    effect_debug_log(g_msg_landsplash_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SAHAGIN_DIVE_PARTICLE_SPLASH);
    if (index == 0) {
        SetPartPosition(part, -102.213264f, -120.44088f, -0.441483f);
        SetPartScale(part, 0.075f);
    } else if (index == 1) {
        SetPartPosition(part, 27.786743f, -120.44087f, -128.44148f);
        SetPartScale(part, 0.075f);
    } else if (index == 2) {
        SetPartPosition(part, -30.321632f, -120.84479f, 61.540085f);
        SetPartScale(part, 0.097999f);
    }
    SetPartAngles(part, 0, 0, 0);
    return 1;
}
