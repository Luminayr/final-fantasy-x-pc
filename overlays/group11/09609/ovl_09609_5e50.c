/* Overlay 09609: Wakka's Reels, the three balls of Aurochs Reels that are thrown at once: throw, flight and impact.
 * Only the first of them deals the damage, to all targets of the group. */
#include "scene.h"
#include "ffx/chr_shade.h"
#include "vu0.h"
#include "ovl_resident.h"
#include "externs.h"
#include "vu0_overlay.h"

extern struct Oef2Hdr g_effect_oef2_data;
extern struct Oef2Hdr g_tex_se_oef2_data;

extern void blitz_weapon_draw_mdc(void *, void *, s32);

void reels_aurochs_ball_flight_task_with_se(P8Task *task) {
    EffectVec pos;
    TrailFlight *flight;
    ReelsScene *scene;
    TrailBurst *burst;
    float *end;
    float *start;
    float left;
    s32 i;

    flight = task->arg.work;
    scene = g_scene;
    burst = &scene->burst;

    if (flight->remaining > 0) {
        flight->remaining--;
    }

    end = flight->end;
    start = flight->start;
    left = (float)flight->remaining / (float)flight->duration;
    for (i = 0; i < 3; i++) {
        ((float *)&pos)[i] = end[i] * (1.0f - left) + start[i] * left;
    }
    pos.w = 1.0f;

    blitz_weapon_draw_mdc(flight->angles, &pos, 0x80);
    MMI_COPY_VEC_A3(&flight->moving.trans.v, &pos);

    if (flight->remaining <= 0) {
        P8PObj *impact;
        s32 particle;
        if (flight->target == 0) {
            particle = REELS_AUROCHS_HIT_DAMAGE;
            for (i = 0; i < scene->current->count; i++) {
                effect_apply_damage(effect_target_get_chr_id(scene->current->targets[i]), 0);
            }
            effect_vibrate_stream_play(&g_effect_oef2_data, 1, 2);
            effect_se_3d_play(&g_tex_se_oef2_data, 0x12, end, 0x100);
        } else {
            particle = REELS_AUROCHS_HIT;
        }

        impact = &flight->impact;
        particle_mgr_start(&g_particle_mgr, impact, particle, 0.4f, 0, 0, 0);
        MMI_COPY_VEC_A3(&flight->impact.trans.v, end);
        impact->rot.v.y = scene->yaw;
        impact->trans.v.y -= 0.5f;
        particle_mgr_free(&g_particle_mgr, &flight->moving);
        burst->completed++;
        effect_task_free(task);
    }
}

void reels_aurochs_throw_triple_fade(void) {
    EffectVec startPos;
    EffectVec targetPos;
    EffectVec yawRot;
    EffectVec offset;
    ReelsScene *scene;
    TrailBurst *burst;
    void *weaponAura;
    TrailFlight *flight;
    P8Task *task;
    s32 i;

    scene = g_scene;
    burst = &scene->burst;
    weaponAura = &scene->objects[33];
    effect_caster_weapon_get_pos(&startPos);
    yawRot.x = 0.0f;
    yawRot.y = scene->yaw;
    yawRot.z = 0.0f;
    yawRot.w = 0.0f;
    offset.w = 1.0f;
    effect_targets_get_center_pos(&targetPos);
    targetPos.y = effect_target_get_ground_y(0);

    flight = burst->items;
    for (i = 0; i < 3; i++, flight++) {

        MMI_COPY_VEC_A3(flight->start, &startPos);
        MMI_COPY_VEC_A3(flight->end, &targetPos);

        /* the first ball goes 25 units above the middle of the targets, the others 40 units to its sides */
        switch (i) {
        case 0:
            offset.x = 0.0f;
            offset.y = -25.0f;
            offset.z = 0.0f;
            break;
        case 1:
            offset.x = 40.0f;
            offset.y = 0.0f;
            offset.z = op_random(15.0f);
            break;
        case 2:
            offset.x = -40.0f;
            offset.y = 0.0f;
            offset.z = op_random(15.0f);
            break;
        }

        vec3_add_rotated_offset(&yawRot, flight->end, &offset);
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
        {
            P8Vec *ballRot = &flight->moving.rot;
            MMI_COPY_VEC_A3(ballRot, flight->angles);
        }
        flight->target = i;
        task = effect_task_alloc(reels_aurochs_ball_flight_task_with_se);
        task->arg.work = flight;
        effect_task_enqueue(task);
    }

    burst->completed = 0;
    burst->count = 3;
    particle_mgr_free(&g_particle_mgr, weaponAura);
    effect_caster_weapon_hide();
    Ch_SetTransparent(effect_caster_weapon_get_handle(), 0.0f, 1);
}
