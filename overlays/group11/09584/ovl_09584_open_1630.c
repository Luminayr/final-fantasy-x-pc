/* Effect 09584: starts one of the four "genko" parts, each at its fixed place with its own size. The fourth has a
 * particle of its own. */
#include "looping_particle.h"
#include "p8_api.h"
#include "externs.h"

extern Slot80 g_swarm_parts[];
extern int g_effect_frame;
extern char g_msg_s1_genko_init[];

int seymour_pyrefly_swarm_init(Slot80 *part)
{
    int index;

    effect_debug_log(g_msg_s1_genko_init, g_effect_frame);
    index = part - g_swarm_parts;
    if (index != 3) {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, PYREFLY_PARTICLE_SWARM_0);
    } else {
        StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, PYREFLY_PARTICLE_SWARM_1);
    }
    switch (index) {
    case 0:
        SetPartPosition(part, -12.4999285f, -10.3998365f, 156.296341f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.075000003f);
        break;
    case 1:
        SetPartPosition(part, -8.49997425f, -8.79989529f, 142.999985f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.0689989999f);
        break;
    case 2:
        SetPartPosition(part, 5.099998f, -11.0999784f, 155.699844f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.0869999975f);
        break;
    case 3:
        SetPartPosition(part, -13.6999884f, 1.30000198f, 132.498993f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.0915959999f);
        break;
    }
    return 1;
}
