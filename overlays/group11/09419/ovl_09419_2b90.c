#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s1_shock_init[];

void geosgano_escape_shock_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_shock_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, ESCAPE_PARTICLE_SHOCK);
    SetPartPosition(part, 14.0f, -16.5f, 71.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.04913748056f);
}
