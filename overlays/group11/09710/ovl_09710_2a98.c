#include "looping_particle.h"
#include "externs.h"
#include "macalania_spring_particles.h"

extern Slot80 g_yuna_hand_parts[];
extern u8 g_msg_s2_yuna_hand_init[];

int macalania_spring3_yuna_hand_init(Slot80 *part)
{
    effect_debug_log(g_msg_s2_yuna_hand_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SPRING_PARTICLE_HAND);

    if (part - g_yuna_hand_parts == 0) {
        SetPartPosition(part, -17.399959564208984f, -0.01f, -21.139982223510742f);
        SetPartScale(part, 0.007922999560832977f);
        SetPartAngles(part, 0, 0x7054, 0);
    } else {
        SetPartPosition(part, -12.399955749511719f, -0.01f, -28.039926528930664f);
        SetPartScale(part, 0.007922999560832977f);
        SetPartAngles(part, -0x38E, -0x2AA8, 0);
    }
    return 1;
}
