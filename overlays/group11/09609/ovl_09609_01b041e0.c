#include "scene.h"
#include "vu0.h"
#include "ovl_resident.h"

extern void reels_elem_spawn_particles(s32, float *);
extern void seeded_trail_init(SeededTrail *, ShapeAnimation *);
extern void seeded_trail_draw(SeededTrail *, float (*)[4], float *);

#define REELS_TRAIL_DRAW seeded_trail_draw
#include "../../reels_elem_charge_trail.inc.c"

void reels_elem_fire_trail_init(SeededTrail *sub) {
    seeded_trail_init(sub, *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_SPRITE_FIRE_TRAIL));
    sub->steps = 16;
    sub->spacing = 1.0f;
    sub->endScale = 0.5f;
    sub->startColor.rgba[3] = 0x40;
}
