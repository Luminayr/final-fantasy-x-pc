/* Overlay 09490: Power Shot, the thrown ball (the functions are those of Attack Reels): it flies to the target,
 * starts the hit particle of its weapon model, flashes the screen and rebounds. */
#include "trail_scene.h"
#include "vu0.h"
#include "p8_math.h"

#include "ovl_resident.h"
extern s32 g_attack_hit_particle_ids[];
extern float g_attack_hit_scales[];

extern s32 MsGetSaveChrWeaponModel(s32);

void reels_attack_aura_start(void) {
    TrailScene *scene = g_scene;
    P8PObj *aura = &scene->objects[16];

    particle_mgr_start(&g_particle_mgr, aura, REELS_ATTACK_AURA, 0.5f, 0, 0, 0);
    MMI_COPY_VEC_A3(&aura->trans, &scene->origin);
    scene->bounce.mode = 0;
    aura->rot.f[1] = scene->yaw;
}

void reels_attack_hit_start(TrailFlight *flight, float *angles) {
    P8PObj *hit;
    s32 weapon;

    weapon = MsGetSaveChrWeaponModel(effect_target_get_chr_id(-1)) - 0x4029;
    hit = &flight->impact;
    particle_mgr_start(&g_particle_mgr, hit, g_attack_hit_particle_ids[weapon], g_attack_hit_scales[weapon], 0, 0, particle_apply_damage);
    MMI_COPY_VEC_A3(&hit->trans, flight->end);
    *hit->rot.f = angles[0];
    *(hit->rot.f + 1) = angles[1];
    hit->param.chr = effect_target_get_chr_id(flight->target);
}

#define REELS_REBOUND_TASK reels_attack_ball_rebound_task
#define REELS_FRAME_RUNS (Sg_GetCurExecFrames() != 0)
#include "../../reels_attack_rebound.inc.c"

void reels_attack_ball_flight_task(P8Task *task) {
    EffectVec pos;
    EffectVec rot;
    EffectVec zero;
    TrailFlight *flight;
    TrailScene *scene;
    BounceGroup *balls;
    float *end;
    float *start;
    float *angles;
    float t;
    s32 i;

    flight = task->arg.work;
    scene = g_scene;
    balls = &scene->bounce;

    if (flight->remaining > 0 && Sg_GetCurExecFrames() != 0) {
        flight->remaining--;
    }

    end = flight->end;
    angles = flight->angles;
    start = flight->start;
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

    blitz_weapon_draw_mdc(angles, &pos.x, 0x80);

    if (flight->remaining <= 0) {
        float speed;

        reels_attack_hit_start(flight, angles);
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
        pos.z = -(t * 6.0f);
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
        flight->remaining = 40;

        /* the ball from the caster's hand makes the picture flash */
        if (balls->mode == 1) {
            ColorTrack *flash = &scene->flash;
            flash->blend = 0x48;
            flash->start[3] = 0x80;
            flash->start[2] = 0x80;
            flash->start[1] = 0x80;
            flash->start[0] = 0x80;
            flash->end[0] = 0x80;
            flash->end[1] = 0x80;
            flash->end[2] = 0x80;
            flash->end[3] = 0;
            flash->delay = 0;
            flash->fix = 0;
            effect_color_flash_start(flash, 20);
        }

        task->top->fn = reels_attack_ball_rebound_task;
    }
}
