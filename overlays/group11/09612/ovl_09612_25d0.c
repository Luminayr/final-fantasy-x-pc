/* Effect 09612 (Summon): the pieces of two models fly apart. The number of the callback gives the piece. */
#include "particle_part_scene.h"
#include "ffx/types.h"

extern PartScene9612 *g_scene_work;
extern void debris_ballistic_spin_step(ParticlePart *, void *, void *);

void ifrit_summon_debris_part1_cb(ScriptWork *work, void *context)
{
    PartScene9612 *scene = g_scene_work;
    int index = work->cls->callbackIndex - 0x16;
    debris_ballistic_spin_step(&scene->parts.first[index], work->data, work->data + 0x30);
}

void ifrit_summon_debris_part2_cb(ScriptWork *work, void *context)
{
    PartScene9612 *scene = g_scene_work;
    int index = work->cls->callbackIndex - 4;
    debris_ballistic_spin_step(&scene->parts.second[index], work->data, work->data + 0x30);
}
