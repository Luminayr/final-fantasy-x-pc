/* Effect 09584: starts the part "tame" at its fixed place. */
#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s1_tame_init[];

int seymour_pyrefly_charge_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_tame_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, PYREFLY_PARTICLE_CHARGE);
    SetPartPosition(part, 0.300002009f, -29.4997654f, 138.99852f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.070596002f);
    return 1;
}
