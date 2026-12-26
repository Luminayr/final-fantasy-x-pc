/* Overlay 09490: Power Shot, the script step that throws one ball after the other, 5 to 12 frames apart, from random
 * places round the caster. With bounce.mode 1 the ball starts in the caster's hand. */
#include "trail_scene.h"
#include "vu0.h"

#include "ovl_resident.h"
extern void reels_attack_ball_flight_task(P8Task *);
extern void particle_fade_out_60f_tick(P8PObj *);

void reels_attack_throw_step(EffectScript *script) {
    P8Vec pos;
    EffectVec rot;
    EffectVec offset;
    TrailScene *scene;
    BounceGroup *balls;
    TrailFlight *flight;
    float *end;
    float *start;
    P8Task *task;

    scene = g_scene;
    balls = &scene->bounce;

    if (balls->delay > 0) {
        if (Sg_GetCurExecFrames() != 0) {
            balls->delay--;
        }
        return;
    }

    if (balls->mode == 0) {
        MMI_COPY_VEC_A3(&pos, &scene->origin);
    } else {
        effect_caster_weapon_get_pos(pos.f);
    }

    rot.x = 0.0f;
    flight = &balls->items[balls->next];
    rot.y = scene->yaw;
    rot.z = 0.0f;
    rot.w = 0.0f;
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    offset.w = 1.0f;

    if (balls->mode == 0) {
        offset.x = op_random(5.0f);
        offset.y = op_random(2.0f) + -16.0f;
        vec3_add_rotated_offset(&rot, &pos, &offset);
    }

    start = flight->start;
    MMI_COPY_VEC_A3(start, &pos);

    end = flight->end;
    effect_target_get_pos(0, end, 4);
    if (balls->mode == 0) {
        flight->end[0] += op_random(4.0f);
        flight->end[1] += op_random(4.0f);
        flight->end[2] += op_random(4.0f);
    }

    vec3_dir_to_pitch_yaw(flight->angles, start, end);
    flight->remaining = (s32)(vec3_distance(start, end) / 6.0f);
    if (flight->remaining < 0) {
        flight->remaining = 1;
    }
    flight->duration = flight->remaining;
    flight->target = 0;

    task = effect_task_alloc(reels_attack_ball_flight_task);
    task->arg.work = flight;
    effect_task_enqueue(task);

    balls->delay = (MsRnd() % 8) + 4;
    balls->next++;
    /* after the last ball the aura fades out in 60 frames */
    if (balls->next >= balls->count) {
        P8PObj *aura = &scene->objects[16];
        aura->on_tick = particle_fade_out_60f_tick;
        aura->param.countdown = 0x3C;
        script->state = EFFECT_SCRIPT_RUNNING;
    }
}
