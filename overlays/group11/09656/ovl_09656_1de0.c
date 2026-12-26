/* Effect 09656 (Hellfire, underwater): the caster stands 60 units further forward, turned aside by 30 degrees. After
 * 40 frames the screen shakes for 101 and is blurred from its center. */
#include "model_particle_scene.h"
#include "vector_ops.h"
#include "p8_math.h"
#include "p8_api.h"

extern ParticleScene9607 *g_scene_work;

void dark_hellfire_short_front_stance_start(void) {
    ParticleScene9607 *scene = g_scene_work;
    ParticleShake *shake;

    scene->facing[0] = 0.0f;
    scene->facing[1] = wrapped_angle(scene->heading - 0.52359879f);
    scene->facing[2] = 0.0f;
    effect_target_make_scale_rot_mtx(-1, scene->transform, &scene->facing[0]);
    copy_vec(scene->source, scene->offsetPoint);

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

    SetImpactBurst(&scene->impact, 40);
    effect_zoom_blur_start(&scene->impact, 80);
}
