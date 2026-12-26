#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s0_crash_init[];

int geosgano_crash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s0_crash_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_CRASH);
    SetPartScale(part, 0.295498997f);
    SetPartPosition(part, -163.7202606f, -66.0f, -47.80844879f);
    SetPartAngles(part, 0, 0, 0);
    return 1;
}
