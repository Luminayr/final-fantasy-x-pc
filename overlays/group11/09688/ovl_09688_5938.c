/* Overlay 09688: Wakka's Reels under water, Aurochs Reels: the auras of the caster and the ball, then three balls
 * thrown at once. Only the first of them deals the damage, to all targets of the group. */
#include "scene.h"
#include "ffx/chr_shade.h"
#include "vu0.h"
#include "ovl_resident.h"

static inline void copy_vec(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

extern struct Oef2Hdr g_effect_oef2_data;
extern struct Oef2Hdr g_tex_se_oef2_data;

void blitz_weapon_draw_mdc_underwater(void *rot, void *pos, s32 opacity);

void reels_attack_aura_free(void)
{
    particle_mgr_free(&g_particle_mgr, &g_scene->objects[15]);
}

void reels_aurochs_charge_start(void)
{
    ReelsScene *scene = g_scene;
    P8PppMgr *manager;
    P8PObj *object = &scene->objects[5];

    manager = &g_particle_mgr;
    particle_mgr_start(manager, object, REELS_AUROCHS_AURA, 0.4f, 0, 0, 0);
    copy_vec(scene->objects[5].trans.f, scene->origin);
    {
        float offsetZ = -5.0f;
        float scale;
        float heading;
        scale = 0.08f;
        heading = scene->yaw;
        object->offset.v.z = offsetZ;
        object->rot.v.y = heading;
        object = &scene->objects[32];
        particle_mgr_start(manager, object, REELS_AUROCHS_BALL, scale, 0, 0, 0);
    }
    object->rot.v.y = scene->yaw;
    object->on_tick = effect_caster_weapon_sync_pobj_pos;
}

void reels_aurochs_ground_aura_start_underwater(void)
{
    ReelsScene *scene = g_scene;
    P8PObj *aura = &scene->objects[16];

    particle_mgr_start(&g_particle_mgr, aura, REELS_AUROCHS_GROUND, 0.2f, 0, 0, 0);
    copy_vec(scene->objects[16].trans.f, scene->origin);
    aura->rot.v.y = scene->yaw;
    aura->offset.v.z = -18.0f;
    aura->trans.v.y += 5.0f;
}

void reels_aurochs_throw_flash_start(void)
{
    ReelsScene *scene = g_scene;
    P8PObj *flash = &scene->objects[2];

    particle_mgr_start(&g_particle_mgr, flash, REELS_AUROCHS_THROW_FLASH, 0.1f, 0, 0, 0);
    effect_caster_weapon_get_pos(scene->objects[2].trans.f);
    flash->rot.v.x = 0.031415928f;
    flash->rot.v.y = scene->yaw;
    flash->offset.v.y = 4.0f;
}

void reels_aurochs_ball_flight_task_underwater(P8Task *task)
{
    float pos[4];
    TrailFlight *flight = task->arg.work;
    ReelsScene *scene = g_scene;
    TrailBurst *group = &scene->burst;
    s32 remaining;
    float left;
    float passed;
    s32 i;
    void *position;

    remaining = flight->remaining;
    if (remaining > 0) {
        remaining--;
        flight->remaining = remaining;
    }

    left = (float)remaining / (float)flight->duration;
    passed = 1.0f - left;
    for (i = 0; i < 3; i++) {
        pos[i] = flight->end[i] * passed + flight->start[i] * left;
    }
    pos[3] = 1.0f;
    {
        float *rotation = flight->angles;
        position = &flight->moving.trans.q;
        blitz_weapon_draw_mdc_underwater(rotation, pos, 128);
    }
    MMI_COPY_VEC_A3(position, pos);

    if (flight->remaining <= 0) {
        P8PObj *impact;
        if (flight->target == 0) {
            for (i = 0; i < scene->current->count; i++) {
                effect_apply_damage(effect_target_get_chr_id(scene->current->targets[i]), 0);
            }
            effect_vibrate_stream_play(&g_effect_oef2_data, 1, 2);
            effect_se_3d_play(&g_tex_se_oef2_data, 18, flight->end, 256);
        }
        impact = &flight->impact;
        particle_mgr_start(&g_particle_mgr, impact, REELS_AUROCHS_HIT, 0.4f, 0, 0, 0);
        MMI_COPY_VEC_A3(&impact->trans.q, flight->end);
        impact->rot.v.y = scene->yaw;
        impact->trans.v.y -= 0.5f;
        particle_mgr_free(&g_particle_mgr, &flight->moving);
        {
            TrailBurst *burst = group;
            burst->completed += 1;
        }
        effect_task_free(task);
    }
}

void reels_aurochs_throw_triple_underwater(void)
{
    float start_pos[4];
    float target_pos[4];
    float yaw_rot[4];
    float offset[4];
    ReelsScene *scene = g_scene;
    TrailBurst *burst = &scene->burst;
    TrailFlight *flight = burst->items;
    s32 i;

    effect_caster_weapon_get_pos(start_pos);
    yaw_rot[0] = 0.0f;
    yaw_rot[1] = scene->yaw;
    yaw_rot[2] = 0.0f;
    yaw_rot[3] = 0.0f;
    offset[3] = 1.0f;
    effect_targets_get_center_pos(target_pos);

    for (i = 0; i < 3; i++, flight++) {
        MMI_COPY_VEC_A3(flight->start, start_pos);
        MMI_COPY_VEC_A3(flight->end, target_pos);
        /* the first ball goes 15 units above the middle of the targets, the others 40 units to its sides and 10
         * below */
        switch (i) {
        case 0:
            offset[0] = 0.0f;
            offset[1] = -15.0f;
            offset[2] = 0.0f;
            break;
        case 1:
            offset[0] = 40.0f;
            offset[1] = 10.0f;
            offset[2] = op_random(15.0f);
            break;
        case 2:
            offset[0] = -40.0f;
            offset[1] = 10.0f;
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
        {
            void *dst = &flight->moving.rot.q;
            MMI_COPY_VEC_A3(dst, flight->angles);
        }
        flight->target = i;
        {
            P8Task *task = effect_task_alloc(reels_aurochs_ball_flight_task_underwater);
            task->arg.work = flight;
            effect_task_enqueue(task);
        }
    }

    burst->completed = 0;
    burst->count = 3;
    particle_mgr_free(&g_particle_mgr, &scene->objects[32]);
    effect_caster_weapon_hide();
    Ch_SetTransparent(effect_caster_weapon_get_handle(), 0.0f, 1);
}

void reels_aurochs_wait_done(EffectScript *script)
{
    TrailBurst *burst = &g_scene->burst;

    if (burst->count == burst->completed) {
        burst->finished = 1;
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
