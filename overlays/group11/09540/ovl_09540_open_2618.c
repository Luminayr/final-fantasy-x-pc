/* Effect 09540 (the port of Kilika): starts the large cloud of smoke, "s1_smk_all" in the log texts. */
#include "looping_particle.h"
#include "p8_api.h"
#include "kilika_port_particles.h"

extern int g_effect_frame;
extern char g_msg_s1_smk_all_init[];

int kilika_port_smoke_all_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_smk_all_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, KILIKA_PORT_PARTICLE_SMOKE_ALL);
    SetPartPosition(part, -179.0f, -10.0f, 152.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.2718004f);
    return 1;
}
