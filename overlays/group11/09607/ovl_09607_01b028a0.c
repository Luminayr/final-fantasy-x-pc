/* Overlay 09607: Hellfire, the burst on the ground: flash, blur, shake, two models, and the damage motion of the targets. */
#include "model_particle_scene.h"
#include "vu0.h"
#include "p8_api.h"
#include "hellfire_particles.h"

extern ParticleObjectConfig g_targets;
extern struct P8PppMgr g_particle_mgr[];
extern ParticleScene9607 *g_scene_work;

static inline void copy_vec(void *dst, void *src)
{
    MMI_COPY_VEC_A3(dst, src);
}

void hellfire_ground_burst_start(void)
{
    ParticleScene9607 *scene = g_scene_work;
    ColorTrack *flash;
    BlurTrack *blur;
    ParticleShake *shake;
    ParticleModel *model;
    int i;

    flash = &scene->colors[0];
    flash->start[2] = 0xFF;
    flash->start[1] = 0xFF;
    flash->start[0] = 0xFF;
    flash->start[3] = 0x80;
    flash->end[0] = 0xFF;
    flash->end[1] = 0xFF;
    flash->end[2] = 0xFF;
    flash->end[3] = 0;
    flash->delay = 0;
    flash->blend = 0x48;
    flash->fix = 0;
    effect_color_flash_start(flash, 0x10);

    blur = &scene->phaseBlur;
    blur->start = 0x64;
    blur->delay = 3;
    blur->onFinish = 0;
    blur->end = 0;
    effect_screen_blur_start(blur, 0x64);

    shake = &scene->shakes[0];
    effect_screen_shake_start(shake, 0x30);
    shake->flags |= 3;
    shake->curve[0][0] = 4.0f;
    shake->curve[0][1] = 2.0f;
    shake->curve[1][0] = 4.0f;
    shake->curve[1][1] = 2.0f;
    shake->curve[1][2] = 0;
    shake->curve[0][2] = 0;

    model = &scene->groundHighModel;
    particle_mgr_start(g_particle_mgr, model, HELLFIRE_PARTICLE_GROUND_BURST_HIGH, 0.15f, 0, 0, 0);
    {
        float *position = model->position;
        copy_vec(position, scene->ground);
        model->heading = scene->heading;
        model->position[1] -= 60.0f;
        copy_vec(scene->origin, position);
    }

    model = &scene->groundModel;
    particle_mgr_start(g_particle_mgr, model, HELLFIRE_PARTICLE_GROUND_BURST, 0.5f, 0, 0, 0);
    {
        float *position = model->position;
        MMI_COPY_VEC_A3(position, scene->ground);
    }
    model->heading = scene->heading;
    model->position[1] -= 20.0f;

    for (i = 0; i < g_targets.count; i++) {
        effect_target_set_damage_motion(i, 6);
    }
}
