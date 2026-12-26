/* Effect 09688 (the reels of Wakka, underwater): the trail of fire while an element is charged. It follows the ball for
 * 112 frames and gets shorter in the 16 after that. */
#include "vu0.h"
#include "scene.h"
#include "externs.h"
#include "ovl_resident.h"

extern s32 g_elem_throw_flash_particle_ids[];

extern void seeded_trail_draw_zbias(SeededTrail *trail, float (*m)[4], float *v);
extern void seeded_trail_init(SeededTrail *trail, ShapeAnimation *tex);

#define REELS_TRAIL_DRAW seeded_trail_draw_zbias
#include "../../reels_elem_charge_trail.inc.c"

void reels_elem_fire_trail_init(SeededTrail *trail)
{
    ShapeAnimation *animation = *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_SPRITE_FIRE_TRAIL);
    seeded_trail_init(trail, animation);
    trail->steps = 16;
    trail->spacing = 1.0f;
    trail->endScale = 0.5f;
    trail->startColor.rgba[3] = 0x40;
}

void reels_elem_charge_trail_start(void)
{
    ReelsScene *scene = g_scene;
    TrailGroup *group = &scene->group;

    if (group->mode == 0) {
        reels_elem_fire_trail_init(&group->trail);
    }
    if (group->mode != 1) {
        group->remaining = 113;
        effect_task_enqueue(effect_task_alloc(reels_elem_charge_trail_task));
    }
}

#include "../../reels_elem_throw_flash.inc.c"
