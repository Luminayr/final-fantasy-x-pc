/* Effect 09490 (Power Shot): the flight of a ball that brings an ailment, in a straight line. At its end the hit
 * starts, which does the damage, the glow ends and the hit is counted. */
#include "trail_scene.h"
#include "vu0.h"
#include "ovl_resident.h"

extern s32 g_status_hit_particle_ids[];
extern float g_status_hit_scales[];

static inline void copy_vec(void *dst, void *src) {
    MMI_COPY_VEC_A3(dst, src);
}

void reels_status_hit_start(TrailFlight *flight, float *angles, s32 mode) {
    P8PObj *impact = &flight->impact;

    particle_mgr_start(&g_particle_mgr, impact, g_status_hit_particle_ids[mode], g_status_hit_scales[mode], 0, 0, &particle_apply_damage);
    copy_vec(flight->impact.trans.f, flight->end);
    *impact->rot.f = angles[0];
    *(impact->rot.f + 1) = angles[1];
    impact->param.chr = effect_target_get_chr_id(flight->target);
}

void reels_status_ball_flight_task(P8Task *task) {
    float pos[4];
    TrailFlight *flight = task->arg.work;
    TrailVolley *volley = &g_scene->volley;
    float t;
    s32 i;

    if (flight->remaining > 0) {
        if (Sg_GetCurExecFrames() != 0) {
            flight->remaining--;
        }
    }

    t = (float)flight->remaining / (float)flight->duration;
    for (i = 0; i < 3; i++) {
        pos[i] = flight->end[i] * (1.0f - t) + flight->start[i] * t;
    }
    pos[3] = 1.0f;

    blitz_weapon_draw_mdc(flight->angles, pos, 0x80);
    MMI_COPY_VEC_A3_SRC_FIRST(flight->moving.trans.f, pos);

    if (flight->remaining <= 0) {
        reels_status_hit_start(flight, flight->angles, volley->mode);
        particle_mgr_free(&g_particle_mgr, &flight->moving);
        volley->completed++;
        effect_task_free(task);
    }
}
