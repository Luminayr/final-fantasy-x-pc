#include "model_particle_scene.h"
#include "vu0.h"
#include "p8_api.h"
#include "p8_math.h"
#include "hellfire_particles.h"

extern struct P8PppMgr g_particle_mgr[];
extern ParticleScene9607 *g_scene_work;

extern void hellfire_hand_sparks_task(P8Task *);

void hellfire_front_stance_start(void) {
    ParticleScene9607 *scene = g_scene_work;
    ParticleModel *model;
    ParticleShake *shake;
    P8Task *task;
    float yaw;

    scene->facing[0] = 0;
    yaw = wrapped_angle(scene->heading - 0.5235988f);
    scene->facing[1] = yaw;
    scene->facing[2] = 0;

    effect_target_make_scale_rot_mtx(-1, scene->transform, scene->facing);
    MMI_COPY_VEC_A3(scene->source, scene->offsetPoint);

    model = &scene->burstModel;
    particle_mgr_start(g_particle_mgr, model, HELLFIRE_PARTICLE_FRONT_STANCE, 0.12f, 17, 0, 0);
    MMI_COPY_VEC_A3(scene->burstModel.position, scene->offsetPoint);
    model->heading = scene->facing[1];
    model->position[1] -= 1.0f;
    model->scale[0] = 10.0f;
    model->scale[2] = 30.0f;

    shake = &scene->shakes[0];
    effect_screen_shake_start(shake, 0x10);
    shake->curve[0][0] = 2.0f;
    shake->curve[0][1] = 1.0f;
    shake->curve[0][2] = 0;
    shake->flags |= 3;
    shake->curve[1][0] = 2.0f;
    shake->curve[1][1] = 1.0f;
    shake->curve[1][2] = 0;
    shake->delay = 15;

    shake++;
    effect_screen_shake_start(shake, 0x65);
    SetImpactShake(shake);
    SetImpactBurst(&scene->impact, 124);
    effect_zoom_blur_start(&scene->impact, 0x50);

    task = effect_task_alloc(hellfire_hand_sparks_task);
    task->arg.half[0] = 10;
    task->arg.half[1] = 46;
    effect_task_enqueue(task);
}
