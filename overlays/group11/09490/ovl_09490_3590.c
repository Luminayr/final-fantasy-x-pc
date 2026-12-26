/* Overlay 09490: Power Shot, the three balls of Aurochs Shot that are thrown at once: throw, flight and impact. Only
 * the first of them deals the damage, to all targets. */
#include "trail_scene.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "vu0_overlay.h"

void reels_aurochs_ball_flight_task(P8Task *task) {
    float pos[4];
    TrailFlight *flight = task->arg.work;
    TrailScene *scene = g_scene;
    TrailBurst *burst = &scene->burst;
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
    MMI_COPY_VEC_A3(flight->moving.trans.f, pos);

    if (flight->remaining <= 0) {
        s32 particle;
        P8PObjFn onImpact;
        P8PObj *impact;
        if (flight->target == 0) {
            particle = REELS_AUROCHS_HIT_DAMAGE;
            onImpact = &effect_apply_damage_all;
        } else {
            particle = REELS_AUROCHS_HIT;
            onImpact = 0;
        }
        impact = &flight->impact;
        particle_mgr_start(&g_particle_mgr, impact, particle, 0.4f, 0, 0, onImpact);
        MMI_COPY_VEC_A3(flight->impact.trans.f, flight->end);
        impact->rot.v.y = scene->yaw;
        impact->trans.f[1] -= 0.5f;
        particle_mgr_free(&g_particle_mgr, &flight->moving);
        burst->completed++;
        effect_task_free(task);
    }
}

void reels_aurochs_throw_triple(void) {
    float start_pos[4];
    float target_pos[4];
    float yaw_rot[4];
    float offset[4];
    TrailScene *scene = g_scene;
    TrailBurst *burst = &scene->burst;
    P8PObj *weaponAura = &scene->objects[34];
    TrailFlight *flight;
    s32 i;

    effect_caster_weapon_get_pos(start_pos);
    yaw_rot[0] = 0.0f;
    yaw_rot[1] = scene->yaw;
    yaw_rot[2] = 0.0f;
    yaw_rot[3] = 0.0f;
    offset[3] = 1.0f;
    effect_targets_get_center_pos(target_pos);
    target_pos[1] = effect_target_get_ground_y(0);

    flight = burst->items;
    for (i = 0; i < 3; i++, flight++) {
        P8Task *task;

        MMI_COPY_VEC_A3(flight->start, start_pos);
        MMI_COPY_VEC_A3(flight->end, target_pos);

        /* the first ball goes 25 units above the middle of the targets, the others 40 units to its sides */
        switch (i) {
            case 0:
                offset[0] = 0.0f;
                offset[1] = -25.0f;
                offset[2] = 0.0f;
                break;
            case 1:
                offset[0] = 40.0f;
                offset[1] = 0.0f;
                offset[2] = op_random(15.0f);
                break;
            case 2:
                offset[0] = -40.0f;
                offset[1] = 0.0f;
                offset[2] = op_random(15.0f);
                break;
        }

        vec3_add_rotated_offset(yaw_rot, flight->end, offset);
        vec3_dir_to_pitch_yaw(flight->angles, flight->start, flight->end);
        flight->remaining = (s32)(vec3_distance(flight->start, flight->end) / 10.0f);
        if (flight->remaining < 0) {
            flight->remaining = 1;
        }
        /* 10 units a frame; the first one takes 2 frames longer */
        if (i == 0) {
            flight->remaining += 2;
        }
        flight->duration = flight->remaining;
        particle_mgr_start(&g_particle_mgr, &flight->moving, REELS_AUROCHS_BALL_TRAIL, 0.08f, 0, 0, 0);
        MMI_COPY_VEC_A3(flight->moving.rot.f, flight->angles);
        flight->target = i;
        task = effect_task_alloc(reels_aurochs_ball_flight_task);
        task->arg.work = flight;
        effect_task_enqueue(task);
    }

    burst->completed = 0;
    burst->count = 3;
    particle_mgr_free(&g_particle_mgr, weaponAura);
    effect_caster_weapon_hide();
}
