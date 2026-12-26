/* Effect 09490 (Power Shot): the ball with an element. When it is thrown the glow around it ends, except with fire,
 * and a flash starts at the ball. When it hits, the particle for the element starts and does the damage. */
#include "trail_scene.h"
#include "vu0.h"

extern s32 g_elem_throw_flash_particle_ids[];
extern s32 g_elem_hit_particle_ids[];

void reels_elem_throw_flash_start(void) {
    TrailScene *work = g_scene;
    TrailGroup *group = &work->group;
    P8PObj *flash;
    s32 index;

    if (group->mode != 0) {
        particle_mgr_free(&g_particle_mgr, group->source);
    }
    index = g_elem_throw_flash_particle_ids[group->mode];
    flash = &work->objects[index];
    particle_mgr_start(&g_particle_mgr, flash, index, 0.2f, 0, 0, 0);
    effect_caster_weapon_get_pos(flash->trans.f);
    *(flash->rot.f + 1) = work->yaw;
    flash->offset.v.y = 3.0f;
    flash->offset.v.z = -3.0f;
}

void reels_elem_hit_start(TrailFlight *flight, float *angles, s32 mode) {
    P8PObj *impact = &flight->impact;

    particle_mgr_start(&g_particle_mgr, impact, g_elem_hit_particle_ids[mode], 0.2f, 0, 0, particle_apply_damage);
    MMI_COPY_VEC_A3(impact->trans.f, flight->end);
    /* EE GCC allocates the object and impact pointers differently for named lanes. */
    *impact->rot.f = angles[0];
    *(impact->rot.f + 1) = angles[1];
    impact->param.chr = effect_target_get_chr_id(flight->target);
}
