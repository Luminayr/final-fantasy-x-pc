#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s3_fallrock_init[];

void geosgano_escape_fallrock_init(Slot80 *part)
{
    effect_debug_log(g_msg_s3_fallrock_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, ESCAPE_PARTICLE_FALLROCK);
    SetPartPosition(part, -5.0f, -15.5f, 25.0f);
    SetPartAngles(part, 0, -0xE000, 0);
    SetPartScale(part, 0.01549699996f);
}
