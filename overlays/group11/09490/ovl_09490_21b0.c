/* Effect 09490 (Power Shot): the ball with an element flies at every target at once, at 6 units per frame. With fire
 * each ball gets a trail, with the other elements a glow. The ball in the hand of the caster disappears. */
#include "trail_scene.h"
#include "vu0.h"

extern P8Targets g_targets;
extern void reels_elem_ball_flight_task(P8Task *);

void reels_elem_throw_all_targets(void) {
    float pos[4];
    TrailGroup *group = &g_scene->group;
    TrailFlight *flight = group->items;
    s32 count = g_targets.count;
    s32 i;

    effect_caster_weapon_get_pos(pos);

    for (i = 0; i < count; i++, flight++) {
        P8Task *task;
        MMI_COPY_VEC_A3(flight->start, pos);
        effect_target_get_pos(i, flight->end, 4);
        vec3_dir_to_pitch_yaw(flight->angles, flight->start, flight->end);
        flight->remaining = (s32)(vec3_distance(flight->start, flight->end) / 6.0f);
        if (flight->remaining < 0) {
            flight->remaining = 1;
        }
        flight->duration = flight->remaining;
        if (group->mode == 0) {
            reels_elem_fire_trail_init(&flight->trail);
        } else {
            reels_elem_ball_aura_start(flight, group->mode);
            MMI_COPY_VEC_A3(flight->moving.rot.f, flight->angles);
        }
        flight->target = i;
        task = effect_task_alloc(reels_elem_ball_flight_task);
        task->arg.work = flight;
        effect_task_enqueue(task);
    }

    group->count = count;
    group->completed = 0;
    effect_caster_weapon_hide();
}
