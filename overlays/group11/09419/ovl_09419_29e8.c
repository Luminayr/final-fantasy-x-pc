#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s1_hamon_init[];

void geosgano_escape_s1_ripple_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_hamon_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, ESCAPE_PARTICLE_RIPPLE_S1);
    SetPartPosition(part, 15.0f, -15.5f, 77.0f);
    SetPartAngles(part, 0, -0xE000, 0);
    SetPartScale(part, 0.03174849972f);
}
