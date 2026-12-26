#include "looping_particle.h"
#include "p8_api.h"
#include "macalania_spring_particles.h"
extern Slot80 g_hand_ripple_parts[];
extern int g_effect_frame;
extern char g_msg_s2_handhamon_init[];

int macalania_spring3_hand_ripple_init(Slot80 *part)
{
    effect_debug_log(g_msg_s2_handhamon_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_LIMB_RIPPLE);
    if (part - g_hand_ripple_parts == 0) {
        SetPartPosition(part, 2.829998016f, -0.009999999776f, -3.529999018f);
    } else {
        SetPartPosition(part, -4.269999027f, -0.009999999776f, 1.669999003f);
    }
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.1265130043f);
    return 1;
}
