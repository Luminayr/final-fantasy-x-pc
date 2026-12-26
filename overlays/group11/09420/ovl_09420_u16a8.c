#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s3_absorb2_init[];

int effect_unused_stub_return_1(void)
{
    return 1;
}

int geosgano_absorb2_init(Slot80 *part)
{
    effect_debug_log(g_msg_s3_absorb2_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_ABSORB2);
    part->pose.position.x = -159.0841064f;
    part->pose.position.y = -120.2277374f;
    part->pose.position.z = 149.7311249f;
    part->pose.position.w = 0.0f;
    SetPartAngles(part, 0, 0x60D0, 0);
    SetPartScale(part, 0.2326869965f);
    return 1;
}
