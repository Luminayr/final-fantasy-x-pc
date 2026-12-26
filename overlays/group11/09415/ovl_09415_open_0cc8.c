#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern int g_effect_frame;
extern char g_msg_tida_splash_init[];

int sahagin_dive_tidus_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_tida_splash_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SAHAGIN_DIVE_PARTICLE_TIDUS_SPLASH);
    SetPartPosition(part, -25.637573f, -121.32409f, -29.220215f);
    SetPartScale(part, 0.043f);
    SetPartAngles(part, 0, 0, 0);
    return 1;
}
