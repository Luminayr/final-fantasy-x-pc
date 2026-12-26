#include "looping_particle.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern Slot80 g_hand_splash_parts[];
extern int g_effect_frame;
extern char g_msg_s2_hand_splash_init[];

int macalania_spring3_hand_splash_init(Slot80 *part)
{
    effect_debug_log(g_msg_s2_hand_splash_init, g_effect_frame);
    if (part - g_hand_splash_parts == 0) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_HAND_SPLASH_0);
        SetPartScale(part, 0.004638500046f);
    } else {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_HAND_SPLASH_1);
        SetPartScale(part, 0.009277000092f);
    }
    SetPartPosition(part, -7.079995155f, -0.009998999536f, 1.969997048f);
    SetPartAngles(part, 0, 0, 0);
    return 1;
}
