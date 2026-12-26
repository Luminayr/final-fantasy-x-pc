#include "looping_particle.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern int g_effect_frame;
extern char g_msg_s1_splash_dive_init[];

int macalania_spring3_dive_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_splash_dive_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_SPLASH);
    SetPartPosition(part, -45.93997192f, -0.009999999776f, 13.09999657f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.01647759974f);
    return 1;
}
