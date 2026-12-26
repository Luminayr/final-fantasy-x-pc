/* Effect 09540 (the port of Kilika): starts one of the five splashes at its place. The first has a particle of its
 * own, the last is smaller than the others. */
#include "looping_particle.h"
#include "p8_api.h"
#include "kilika_port_particles.h"

extern Slot80 g_splash_parts[];
extern float g_splash_pos_table[][4];
extern int g_effect_frame;
extern char g_msg_s1_splash_init[];

int kilika_port_splash_init(Slot80 *part)
{
    int index;
    float scale;

    effect_debug_log(g_msg_s1_splash_init, g_effect_frame);
    index = part - g_splash_parts;
    if (index == 0) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, KILIKA_PORT_PARTICLE_SPLASH_0);
    } else {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, KILIKA_PORT_PARTICLE_SPLASH_1);
    }
    part->pose.position.x = g_splash_pos_table[index][0];
    part->pose.position.y = g_splash_pos_table[index][1];
    part->pose.position.z = g_splash_pos_table[index][2];
    part->pose.position.w = 1.0f;
    SetPartAngles(part, 0, 0, 0);
    scale = 0.21875f;
    if (index == 4) {
        scale = 0.13125001f;
    }
    SetPartScale(part, scale);
    return 1;
}
