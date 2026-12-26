/* Effect 09540 (the port of Kilika): starts one of the two water ripples, "s1_hamon" in the log texts. The first has
 * a particle and a size of its own. */
#include "looping_particle.h"
#include "p8_api.h"
#include "kilika_port_particles.h"

extern Slot80 g_ripple_parts[];
extern float g_ripple_pos_table[][4];
extern int g_effect_frame;
extern char g_msg_s1_hamon_init[];

int effect_unused_stub_return_1(void)
{
    return 1;
}

int kilika_port_ripple_init(Slot80 *part)
{
    int index;
    float scale;

    effect_debug_log(g_msg_s1_hamon_init, g_effect_frame);
    index = part - g_ripple_parts;
    if (index == 0) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, KILIKA_PORT_PARTICLE_RIPPLE_0);
        scale = 0.1875f;
        part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = scale;
        part->pose.scale[3] = 1.0f;
    } else {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, KILIKA_PORT_PARTICLE_RIPPLE_1);
        scale = 0.209501f;
        part->pose.scale[2] = part->pose.scale[1] = part->pose.scale[0] = scale;
        part->pose.scale[3] = 1.0f;
    }
    part->pose.position.x = g_ripple_pos_table[index][0];
    part->pose.position.y = g_ripple_pos_table[index][1];
    part->pose.position.z = g_ripple_pos_table[index][2];
    part->pose.position.w = 1.0f;
    SetPartAngles(part, 0, 0, 0);
    return 1;
}
