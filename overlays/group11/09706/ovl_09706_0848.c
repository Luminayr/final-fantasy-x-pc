#include "looping_particle.h"

int title_part0_start(Slot80 *part)
{
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, 0);
    SetPartPosition(part, -16.0f, -13.0f, 259.0f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.091646008f);
    return 1;
}
