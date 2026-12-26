/* 09555, the Magus Sisters are summoned: starts the trail behind the tip of the staff, which is drawn in after 40
 * frames, and the sparks, for 75. */
#include "scene.h"

extern void magus_summon_get_staff_tip_pos(float *);
extern void magus_summon_staff_trail_task(P8Task *);

void magus_summon_start_staff_trail(void)
{
    MagusSummonWork *work = g_scene_work;
    AnimatedTrail *trail = &work->staffTrail;
    ShapeAnimation *animation;
    float tip[4];

    animation = *particle_mgr_get_shape_anim(&g_particle_mgr, MAGUS_SPRITE_STAFF_TRAIL);
    magus_summon_get_staff_tip_pos(tip);
    animated_trail_init(trail, animation, tip);

    trail->steps = 320;
    trail->spacing = 0.15f;
    trail->endScale = 2.0f;
    trail->startColor.rgba[3] = 0x40;
    trail->startColor.rgba[2] = 0x40;
    trail->startColor.rgba[1] = 0x40;
    trail->startColor.rgba[0] = 0x40;
    work->trailFrames = 40;
    work->sparkFrames = 75;

    effect_task_enqueue(effect_task_alloc(magus_summon_staff_trail_task));
}
