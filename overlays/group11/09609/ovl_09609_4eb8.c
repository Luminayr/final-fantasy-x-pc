/* Overlay 09609: Wakka's Reels, the balls of Attack Reels. Each flies to its target, hits it and rebounds; the last
 * one, bounce.mode 1, is the caster's own ball and comes back. */
#include "p8_motion.h"
#include "scene.h"
#include "vu0.h"
#include "p8_math.h"

#include "ovl_resident.h"
#include "externs.h"
extern s32 g_attack_hit_particle_ids[];
extern float g_attack_hit_scales[];
extern const P8MotCmd g_ball_return_motion_cmds[];
extern P8Motion g_caster_motion_seq;
extern struct Oef2Hdr g_effect_oef2_data;
extern struct Oef2Hdr g_tex_se_oef2_data;

extern s32 MsGetSaveChrWeaponModel(s32);
extern void blitz_weapon_draw_mdc(void *, void *, s32);

void reels_attack_aura_start(void) {
    ReelsScene *scene = g_scene;
    P8PObj *aura = &scene->objects[13];
    P8Vec *dst;
    P8Vec *src;

    particle_mgr_start(&g_particle_mgr, aura, REELS_ATTACK_AURA, 0.5f, 0, 0, 0);
    dst = &aura->trans;
    src = &scene->origin;
    MMI_COPY_VEC_A3(dst, src);
    scene->bounce.mode = 0;
    aura->rot.v.y = scene->yaw;
}

#include "../../reels_attack_hit_start.inc.c"

#define REELS_REBOUND_TASK reels_attack_ball_rebound_task_ungated
#define REELS_FRAME_RUNS 1
#include "../../reels_attack_rebound.inc.c"
#include "color_flash.h"

void reels_attack_ball_return_task(P8Task *task) {
    EffectVec pos;
    TrailFlight *flight;
    BounceGroup *balls;
    float left;
    s32 i;

    flight = task->arg.work;
    balls = &g_scene->bounce;

    if (flight->remaining > 0) {
        flight->remaining--;
        if (flight->remaining == 8) {
            effect_motion_seq_init(-1, &g_caster_motion_seq, g_ball_return_motion_cmds);
            balls->delay = 0x1F;
        }
        if (flight->remaining == 0) {
            effect_caster_weapon_show();
        }
    }

    {
        float *dst = &pos.x;
        float *from = flight->end;
        float *to = flight->start;
        left = (float)flight->remaining / (float)flight->duration;
        for (i = 0; i < 3; i++) {
            *dst++ = *to++ * (1.0f - left) + *from++ * left;
        }
    }

    pos.y = bezier_eval_quad(flight->start[1], flight->start[1] - 15.0f, flight->end[1], left);
    pos.w = 1.0f;

    if (flight->remaining <= 0) {
        balls->delay--;
        effect_target_get_opt_pos(-1, 5, &pos);
    }

    if (flight->remaining > 0) {
        blitz_weapon_draw_mdc(flight->angles, &pos, 0x80);
    }

    if (flight->remaining <= 0 && balls->delay <= 0) {
        balls->completed++;
        effect_task_free(task);
    }
}

void reels_attack_ball_flight_task_with_return(P8Task *task) {
    EffectVec pos;
    EffectVec rot;
    EffectVec zero;
    TrailFlight *flight;
    ReelsScene *scene;
    BounceGroup *balls;
    float *end;
    float *start;
    float *angles;
    float t;
    s32 i;

    flight = task->arg.work;
    scene = g_scene;
    balls = &scene->bounce;

    if (flight->remaining > 0) {
        flight->remaining--;
    }

    end = flight->end;
    start = flight->start;
    angles = flight->angles;
    {
        float *dst = &pos.x;
        float *from = start;
        float *to = end;
        t = (float)flight->remaining / (float)flight->duration;
        for (i = 0; i < 3; i++) {
            *dst++ = *to++ * (1.0f - t) + *from++ * t;
        }
    }
    pos.w = 1.0f;

    blitz_weapon_draw_mdc(angles, &pos, 0x80);

    if (flight->remaining <= 0) {
        reels_attack_hit_start_with_se(flight, angles);

        /* the caster's own ball makes the picture flash and comes back, 8 frames slower */
        if (balls->mode == 1) {
            ColorTrack *flash = &scene->flash;
            set_flash(flash, 0x80, 0x80, 0, 0);
            effect_color_flash_start(flash, 0x14);
            flight->remaining = flight->duration = flight->duration + 8;
            effect_target_get_opt_pos(-1, 0xB, start);
            task->top->fn = reels_attack_ball_return_task;
        } else {
            float speed;

            MMI_COPY_VEC_A3(start, &pos);

            zero.x = 0.0f;
            zero.y = 0.0f;
            zero.z = 0.0f;
            zero.w = 1.0f;
            MMI_COPY_VEC_A3(flight->velocity, &zero);

            /* The rebound: up with 2 to 4 units a frame, forwards or backwards and to the side by chance, but never
             * straight up. `pos` is the velocity now, not the place. */
            pos.x = op_random(1.0f);
            pos.y = -(op_random(1.0f) + 3.0f);
            t = op_random(0.2f) + 0.1f;
            if (t < 0.05f && t > -0.05f) {
                t = 0.1f;
            }
            pos.z = -(t * 10.0f);
            pos.w = 1.0f;
            vec3_add_rotated_offset(angles, flight->velocity, &pos);
            vec3_dir_to_pitch_yaw(&rot, &zero, &pos);

            pos.x = 0.0f;
            pos.y = 0.0f;
            pos.z = -0.7f;
            pos.w = 1.0f;
            MMI_COPY_VEC_A3(flight->direction, &zero);
            vec3_add_rotated_offset(&rot, flight->direction, &pos);

            /* from here on `end` holds the first velocity and its length */
            MMI_COPY_VEC_A3(end, flight->velocity);

            VU0_LENGTH_XYZ_A3(speed, flight->velocity);
            flight->end[3] = speed;

            flight->angularVelocity[0] = (op_random(0.1f) + 0.05f) * PI;
            flight->angularVelocity[1] = -(op_random_p(0.1f) + 0.05f) * PI;
            flight->angularVelocity[2] = 0.0f;
            flight->remaining = 0x28;
            task->top->fn = reels_attack_ball_rebound_task_ungated;
        }
    }
}
