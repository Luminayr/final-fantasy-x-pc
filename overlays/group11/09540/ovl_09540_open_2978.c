/* Effect 09540 (the port of Kilika): starts one of the 23 puffs of smoke at its place, with a random size;
 * "s1_smk_vib" in the log texts. */
#include "looping_particle.h"
#include "random_unit.h"
#include "p8_api.h"
#include "kilika_port_particles.h"

extern Slot80 g_smoke_vib_parts[];
extern float g_smoke_vib_pos_table[][4];
extern int g_effect_frame;
extern char g_msg_s1_smk_vib_init[];

int rand(void);

int kilika_port_smoke_vib_init(Slot80 *part)
{
    int index;

    effect_debug_log(g_msg_s1_smk_vib_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, KILIKA_PORT_PARTICLE_SMOKE_VIB);
    index = part - g_smoke_vib_parts;
    part->pose.position.x = g_smoke_vib_pos_table[index][0];
    part->pose.position.y = g_smoke_vib_pos_table[index][1];
    part->pose.position.z = g_smoke_vib_pos_table[index][2];
    part->pose.position.w = 1.0f;
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, RANDOM_SIGNED() * 0.0625f + 0.1875f);
    return 1;
}
