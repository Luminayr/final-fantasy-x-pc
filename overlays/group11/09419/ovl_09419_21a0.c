#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s2_roof_init[];

void geosgano_escape_roof_init(Slot80 *part)
{
    effect_debug_log(g_msg_s2_roof_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, ESCAPE_PARTICLE_ROOF);
    SetPartPosition(part, 8.0f, -34.5f, 26.0f);
    SetPartAngles(part, 0, -0xF800, 0);
    SetPartScale(part, 0.1104919985f);
}
