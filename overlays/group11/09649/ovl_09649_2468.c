#include "model_particle_scene.h"
#include "vu0.h"
#include "p8_math.h"
#include "p8_api.h"

extern ParticleScene9649 *g_scene_work;

void hellfire_short_front_stance_start(void) {
    ParticleScene9649 *scene = g_scene_work;
    ParticleShake *shake;
    Burst *impact;

    scene->facing[0] = 0.0f;
    scene->facing[1] = scene->heading;
    scene->facing[2] = 0.0f;
    wrap_angle(&scene->facing[1], -0.52359879f);
    effect_target_make_scale_rot_mtx(-1, scene->transform, &scene->facing[0]);
    copy_vec(scene->transform[3], scene->stancePlace);

    shake = &scene->shakes[0];
    effect_screen_shake_start(shake, 0x65);
    shake->curve[0][0] = 1.5f;
    shake->curve[0][1] = 0.0f;
    shake->curve[0][2] = 1.0f;
    shake->curve[1][0] = 1.5f;
    shake->curve[1][1] = 0.0f;
    shake->curve[1][2] = 1.0f;
    shake->delay = 0x28;
    shake->flags |= 3;

    impact = &scene->impact;
    SetImpactBurst(impact, 0x28);
    effect_zoom_blur_start(impact, 0x50);
}
