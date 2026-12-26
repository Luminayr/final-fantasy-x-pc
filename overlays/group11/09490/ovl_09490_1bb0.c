#include "trail_scene.h"
#include "vu0.h"
#include "vector_ops.h"

#include "ovl_resident.h"
void reels_elem_charge_trail_task_gated(P8Task *task) {
    EffectVec mat[4];
    float pos[4];
    TrailGroup *group = &g_scene->group;
    SeededTrail *trail;

    if (group->remaining > 0) {
        if (Sg_GetCurExecFrames() != 0) {
            group->remaining--;
        }
    }

    trail = &group->trail;
    effect_caster_weapon_get_pos(pos);

    if (group->remaining <= 0) {
        if (group->mode == 0 && trail->steps > 0) {
            if (Sg_GetCurExecFrames() != 0) {
                trail->steps--;
            }
            MMI_COPY_VEC_A3(pos, group->lastPosition);
        } else {
            effect_task_free(task);
            return;
        }
    } else {
        if (Sg_GetCurExecFrames() != 0) {
            reels_elem_spawn_particles(group->mode, pos);
        }
        MMI_COPY_VEC_A3(group->lastPosition, pos);
    }

    if (group->mode == 0) {
        sceVu0UnitMatrix(mat);
        mat[2].z = 0.2f;
        mat[1].y = 0.2f;
        mat[0].x = 0.2f;
        seeded_trail_draw_zbias_gated(trail, mat, pos);
    }
}

void reels_elem_fire_trail_init(SeededTrail *trail) {
    seeded_trail_init(trail, *particle_mgr_get_shape_anim(&g_particle_mgr, REELS_SPRITE_FIRE_TRAIL));
    trail->steps = 0x10;
    trail->spacing = 1.0f;
    trail->endScale = 0.5f;
    trail->startColor.rgba[3] = 0x40;
}
