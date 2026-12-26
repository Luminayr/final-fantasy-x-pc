#include "scene.h"
#include "vu0.h"

extern void reels_status_hit_start_with_se(TrailFlight *, float *, s32);
extern void blitz_weapon_draw_mdc(float *, float *, s32);

void reels_status_ball_flight_task_with_se(P8Task *task) {
    float pos[4];
    TrailFlight *flight = task->arg.work;
    TrailVolley *volley = &g_scene->volley;
    float *angles;
    float startWeight;
    float endWeight;
    s32 i;

    if (flight->remaining > 0) {
        flight->remaining--;
    }
    startWeight = (float)flight->remaining / (float)flight->duration;
    angles = flight->angles;
    endWeight = 1.0f - startWeight;
    for (i = 0; i < 3; i++) {
        pos[i] = flight->end[i] * endWeight + flight->start[i] * startWeight;
    }
    pos[3] = 1.0f;
    blitz_weapon_draw_mdc(angles, pos, 0x80);
    MMI_COPY_VEC_A3(flight->moving.trans.f, pos);
    if (flight->remaining <= 0) {
        reels_status_hit_start_with_se(flight, angles, volley->mode);
        particle_mgr_free(&g_particle_mgr, &flight->moving);
        volley->completed++;
        effect_task_free(task);
    }
}
