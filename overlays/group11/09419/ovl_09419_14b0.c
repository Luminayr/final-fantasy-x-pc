#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_s0_distortion_init[];

void geosgano_escape_distortion_init(Slot80 *part)
{
    effect_debug_log(g_msg_s0_distortion_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, ESCAPE_PARTICLE_DISTORTION);
    SetPartPosition(part, 11.0f, -15.5f, 1.0f);
    SetPartAngles(part, 0, 0x7C00, 0);
    SetPartScale(part, 0.08449500054f);
}

int geosgano_escape_distortion_update(Slot80 *p)
{
#include "shared/slot80_09419_body.inc.c"
}
