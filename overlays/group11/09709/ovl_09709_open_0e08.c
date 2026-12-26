/* Effect 09709 (water around Tidus and Yuna): starts the splash at its fixed place, "s1_splash_rise" in the log
 * texts. */
#include "looping_particle.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"

extern int g_effect_frame;
extern char g_msg_s1_splash_rise_init[];

int macalania_spring2_rise_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_splash_rise_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_SPLASH);
    SetPartPosition(part, -44.5499763f, -0.00999999978f, -0.529996991f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.0155570004f);
    return 1;
}
