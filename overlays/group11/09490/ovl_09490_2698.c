/* Effect 09490 (Power Shot): the ball that brings an ailment flies at every target at once, with a glow and at 8
 * units per frame. The ball in the hand of the caster disappears. */
#include "trail_scene.h"
#include "vu0.h"

extern P8Targets g_targets;
extern void reels_status_ball_flight_task(P8Task *);

void reels_status_throw_all_targets(void) {
    float pos[4];
    TrailVolley *volley = &g_scene->volley;
    TrailFlight *flight = volley->items;
    s32 count = g_targets.count;
    s32 i;

    effect_caster_weapon_get_pos(pos);

    for (i = 0; i < count; i++, flight++) {
        P8Task *task;
        MMI_COPY_VEC_A3(flight->start, pos);
        effect_target_get_pos(i, flight->end, 4);
        vec3_dir_to_pitch_yaw(flight->angles, flight->start, flight->end);
        flight->remaining = (s32)(vec3_distance(flight->start, flight->end) * 0.125f);
        if (flight->remaining < 0) {
            flight->remaining = 1;
        }
        flight->duration = flight->remaining;
        reels_status_ball_aura_start(flight, volley->mode);
        MMI_COPY_VEC_A3(flight->moving.rot.f, flight->angles);
        flight->target = i;
        task = effect_task_alloc(&reels_status_ball_flight_task);
        task->arg.work = flight;
        effect_task_enqueue(task);
    }

    volley->count = count;
    volley->completed = 0;
    particle_mgr_free(&g_particle_mgr, volley->source);
    effect_caster_weapon_hide();
}
