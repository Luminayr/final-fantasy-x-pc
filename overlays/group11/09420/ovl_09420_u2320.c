#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s0_distortion_init[];

int geosgano_distortion_init(Slot80 *part)
{
    effect_debug_log(g_msg_s0_distortion_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, GEOSGANO_PARTICLE_DISTORTION);
    SetPartPosition(part, -31.72026062f, -69.0f, -57.80844879f);
    SetPartAngles(part, 0, -0x3400, 0);
    SetPartScale(part, 0.06949499995f);
    return 1;
}
