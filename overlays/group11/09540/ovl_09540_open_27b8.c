/* Effect 09540 (the port of Kilika): starts one of the eight falling clouds of smoke at its place, "s1_smk_fall" in
 * the log texts. */
#include "looping_particle.h"
#include "p8_api.h"
#include "kilika_port_particles.h"

extern Slot80 g_smoke_fall_parts[];
extern float g_smoke_fall_pos_table[][4];
extern int g_effect_frame;
extern char g_msg_s1_smk_fall_init[];

int kilika_port_smoke_fall_init(Slot80 *part)
{
    int index;

    effect_debug_log(g_msg_s1_smk_fall_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, KILIKA_PORT_PARTICLE_SMOKE_FALL);
    index = part - g_smoke_fall_parts;
    part->pose.position.x = g_smoke_fall_pos_table[index][0];
    part->pose.position.y = g_smoke_fall_pos_table[index][1];
    part->pose.position.z = g_smoke_fall_pos_table[index][2];
    part->pose.position.w = 1.0f;
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.151501f);
    return 1;
}
