/* Overlay 09688: Wakka's Reels under water, the throw of Status Reels and the balls of Attack Reels: flight, hit, and
 * then they sink and fade out, or the last one, bounce.mode 1, comes back to the caster. */
#include "p8_motion.h"
#include "scene.h"
#include "ffx/chr_shade.h"
#include "vu0.h"
#include "p8_math.h"

#include "ovl_resident.h"
#include "color_flash.h"
extern struct Oef2Hdr g_effect_oef2_data;
extern struct Oef2Hdr g_tex_se_oef2_data;
extern s32 g_attack_hit_particle_ids[];
extern float g_attack_hit_scales[];
extern P8Motion g_caster_motion_seq;
extern const P8MotCmd g_ball_return_motion_cmds[];

void reels_status_ball_aura_start(void *item, s32 mode);
void reels_status_ball_flight_task_underwater(P8Task *);
s32 MsGetSaveChrWeaponModel(s32 id);
void blitz_weapon_draw_mdc_underwater(void *rot, void *pos, s32 opacity);
void effect_caster_weapon_show(void);

void reels_attack_ball_drift_task_underwater(P8Task *task);
void reels_attack_ball_return_task_underwater(P8Task *task);

#define REELS_STATUS_FLIGHT_TASK reels_status_ball_flight_task_underwater
#include "../../reels_status_throw_targets.inc.c"

void reels_status_wait_done(EffectScript *script)
{
    TrailVolley *volley = &g_scene->volley;

    if (volley->count == volley->completed) {
        volley->finished = 1;
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}

void reels_attack_aura_start(void)
{
    ReelsScene *scene = g_scene;
    P8PObj *aura = &scene->objects[15];

    particle_mgr_start(&g_particle_mgr, aura, REELS_ATTACK_AURA, 0.5f, 0, 0, 0);
    copy_vec(&aura->trans.q, scene->origin);
    scene->bounce.mode = 0;
    aura->rot.v.y = scene->yaw;
}

#include "../../reels_attack_hit_start.inc.c"

void reels_attack_ball_drift_task_underwater(P8Task *task)
{
    float previous[4];
    TrailFlight *flight = task->arg.work;
    BounceGroup *balls = &g_scene->bounce;
    s32 alpha;

    if (flight->remaining > 0) {
        flight->remaining--;
    }
    {
        float *position = flight->start;
        float *velocity;
        copy_vec(previous, position);
        velocity = flight->velocity;
        flight->velocity[1] += 0.05f;
        VU0_ADD_XYZ_INPLACE(position, velocity);
    }

    wrap_angle(&flight->angles[0], flight->angularVelocity[0]);
    wrap_angle(&flight->angles[1], flight->angularVelocity[2]);

    alpha = 128;
    if (flight->remaining < 20) {
        alpha = fade_level(128, 0, flight->remaining, 20);
    }
    blitz_weapon_draw_mdc_underwater(flight->angles, flight->start, alpha);
    if (flight->remaining <= 0) {
        balls->completed += 1;
        effect_task_free(task);
    }
}

void reels_attack_ball_return_task_underwater(P8Task *task)
{
    float position[4];
    TrailFlight *flight = task->arg.work;
    BounceGroup *balls = &g_scene->bounce;
    float left;
    float passed;
    s32 i;

    if (flight->remaining > 0) {
        flight->remaining--;
        if (flight->remaining == 8) {
            effect_motion_seq_init(-1, &g_caster_motion_seq, g_ball_return_motion_cmds);
            balls->delay = 39;
        }
        if (flight->remaining == 0) {
            effect_caster_weapon_show();
        }
    }

    left = (float)flight->remaining / (float)flight->duration;
    passed = 1.0f - left;
    for (i = 0; i < 3; i++) {
        position[i] = flight->start[i] * passed + flight->end[i] * left;
    }
    position[1] = bezier_eval_quad(flight->start[1], flight->start[1] - 15.0f, flight->end[1], left);
    position[3] = 1.0f;

    if (flight->remaining <= 0) {
        balls->delay -= 1;
        effect_target_get_opt_pos(-1, 5, position);
    }
    if (flight->remaining > 0) {
        blitz_weapon_draw_mdc_underwater(flight->angles, position, 128);
    }
    if (flight->remaining <= 0 && balls->delay <= 0) {
        balls->completed += 1;
        effect_task_free(task);
    }
}

void reels_attack_ball_flight_task_underwater(P8Task *task)
{
    float position[4];
    float angles[4];
    float origin[4];
    TrailFlight *flight = task->arg.work;
    ReelsScene *scene = g_scene;
    BounceGroup *balls = &scene->bounce;
    float t;
    float passed;
    s32 i;

    if (flight->remaining > 0) {
        flight->remaining--;
    }

    t = (float)flight->remaining / (float)flight->duration;
    passed = 1.0f - t;
    for (i = 0; i < 3; i++) {
        position[i] = flight->end[i] * passed + flight->start[i] * t;
    }
    position[3] = 1.0f;
    blitz_weapon_draw_mdc_underwater(flight->angles, position, 128);

    if (flight->remaining <= 0) {
        reels_attack_hit_start_with_se(flight, flight->angles);
        /* the caster's own ball makes the picture flash and comes back, 8 frames slower */
        if (balls->mode == 1) {
            ColorTrack *flash = &scene->flash;
            set_flash(flash, 128, 128, 0, 0);
            effect_color_flash_start(flash, 20);
            flight->duration += 8;
            flight->remaining = flight->duration;
            effect_target_get_opt_pos(-1, 11, flight->start);
            task->top->fn = reels_attack_ball_return_task_underwater;
        } else {
            copy_vec(flight->start, position);
            origin[0] = 0.0f;
            origin[1] = 0.0f;
            origin[2] = 0.0f;
            origin[3] = 1.0f;
            copy_vec(flight->velocity, origin);
            /* The rebound: up with a half to one and a half units a frame, on forwards and to the side by chance, but
             * never straight up. `position` is the velocity now, not the place. */
            position[0] = op_random(0.5f);
            position[1] = -(op_random(0.5f) + 1.0f);
            t = op_random(0.05f) + 0.05f;
            if (t < 0.025f && t > -0.025f) {
                t = 0.05f;
            }
            position[2] = -(t * 10.0f);
            position[3] = 1.0f;
            vec3_add_rotated_offset(flight->angles, flight->velocity, position);
            vec3_dir_to_pitch_yaw(angles, origin, position);
            position[0] = 0.0f;
            position[1] = 0.0f;
            position[2] = -0.7f;
            position[3] = 1.0f;
            copy_vec(flight->direction, origin);
            vec3_add_rotated_offset(angles, flight->direction, position);
            /* from here on `end` holds the first velocity and its length */
            copy_vec(flight->end, flight->velocity);
            VU0_LENGTH_XYZ_A3(flight->end[3], flight->velocity);
            flight->angularVelocity[0] = (op_random(0.1f) + 0.05f) * PI;
            flight->angularVelocity[1] = -(op_random_p(0.1f) + 0.05f) * PI;
            flight->angularVelocity[2] = 0.0f;
            flight->remaining = 40;
            task->top->fn = reels_attack_ball_drift_task_underwater;
        }
    }
}

void reels_attack_volley_init_selected(void)
{
    ReelsScene *scene = g_scene;
    BounceGroup *balls = &scene->bounce;

    if (balls->mode == 1) {
        effect_caster_weapon_hide();
        balls->delay = 0;
    } else {
        balls->delay = 0;
    }
    {
        FlightSlot *slot = scene->current;
        balls->next = 0;
        balls->count = slot->count;
    }
    balls->completed = 0;
}
