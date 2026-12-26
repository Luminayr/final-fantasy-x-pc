#include "trail_scene.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "vector_ops.h"
void reels_elem_ball_flight_task(P8Task *task) {
    EffectVec mat[4];
    float pos[4];
    TrailFlight *flight = task->arg.work;
    TrailGroup *group = &g_scene->group;
    SeededTrail *trail = &flight->trail;
    s32 i;

    if (flight->remaining > 0) {
        if (Sg_GetCurExecFrames() != 0) {
            flight->remaining--;
        }
    }

    if (flight->remaining >= 0) {
        float t = (float)flight->remaining / (float)flight->duration;
        for (i = 0; i < 3; i++) {
            pos[i] = flight->end[i] * (1.0f - t) + flight->start[i] * t;
        }
        pos[3] = 1.0f;

        if (Sg_GetCurExecFrames() != 0) {
            reels_elem_spawn_particles(group->mode, pos);
        }
        blitz_weapon_draw_mdc(flight->angles, pos, 0x80);
        MMI_COPY_VEC_A3_SRC_FIRST(flight->moving.trans.f, pos);

        if (flight->remaining == 0) {
            reels_elem_hit_start(flight, flight->angles, group->mode);
            if (group->mode != 0) {
                particle_mgr_free(&g_particle_mgr, &flight->moving);
                group->completed++;
                effect_task_free(task);
                return;
            }
            flight->remaining--;
        }
    } else {
        if (trail->steps > 0) {
            if (Sg_GetCurExecFrames() != 0) {
                trail->steps--;
            }
            MMI_COPY_VEC_A3(pos, flight->end);
        } else {
            group->completed++;
            effect_task_free(task);
            return;
        }
    }

    if (group->mode == 0) {
        sceVu0UnitMatrix(mat);
        mat[2].z = 0.2f;
        mat[1].y = 0.2f;
        mat[0].x = 0.2f;
        seeded_trail_draw_zbias_gated(trail, mat, pos);
    }
}
