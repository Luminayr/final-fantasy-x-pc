/* Effect 09414 (event, a Sahagin is eaten): starts particle 3 at one of two places, by the number of its slot. */
#include "looping_particle.h"
#include "externs.h"

extern Slot80 g_rock_parts[];

void sahagin_eaten_rock_init(Slot80 *part)
{
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, SAHAGIN_EATEN_PARTICLE_ROCK);
    if (part - g_rock_parts == 0) {
        SetPartPosition(part, 20.412626f, -35.943253f, -142.4654f);
        SetPartAngles(part, 0, -0x5600, 0);
        SetPartScale(part, 0.412496f);
    } else {
        SetPartPosition(part, 27.721119f, -26.273674f, -184.31947f);
        SetPartAngles(part, 0, 0, 0);
        SetPartScale(part, 0.723492f);
    }
}
