/* Effect 09612 (Summon): the start of the eruption. A particle with sound appears at its place and the light goes
 * down to half; a second particle follows after 50 frames. The screen is blurred twice, and with the second blur,
 * after 102 frames, it shakes. */
#include "particle_part_scene.h"
#include "vector_ops.h"
#include "externs.h"
#include "ifrit_particles.h"

extern PartScene9612 *g_scene_work;
extern P8SeqCmd g_eruption_intro_sound_cmds[];

P8PObj *particle_mgr_start(void *, P8PObj *, int, float, int, int, P8PObjFn);
void effect_sound_seq_init(P8SoundSequence *, void *, void *);
void effect_screen_fade_gray_start(P8Fade *, float, float, int, int);
void effect_screen_blur_start(BlurTrack *, s32);
void effect_screen_shake_start(ParticleShake *, s32);

void dark_ifrit_summon_eruption_intro_start(void) {
    PartScene9612 *scene = g_scene_work;
    P8PObj *particle = &scene->parts.objects[2];
    BlurTrack *blur;
    ParticleShake *shake;

    scene->w1804 = 0;
    particle_mgr_start(&g_particle_mgr_cfg0, particle, IFRIT_PARTICLE_ERUPTION_2, 0.003f, 50, 0, 0);
    copy_vec(particle->trans.f, scene->eruption);
    particle->rot.v.y = scene->yaw;
    particle->trans.f[1] -= 0.2f;

    particle = &scene->parts.objects[1];
    particle_mgr_start(&g_particle_mgr_cfg0, particle, IFRIT_PARTICLE_ERUPTION_1, 0.035f, 0, 0, 0);
    copy_vec(particle->trans.f, scene->eruption);
    effect_sound_seq_init(&scene->sound, &g_tex_se_oef2_data, g_eruption_intro_sound_cmds);
    particle->attachment = &scene->sound;
    particle->rot.v.y = scene->yaw;
    particle->trans.f[1] -= 0.5f;
    particle->offset.v.x = -0.7f;
    effect_screen_fade_gray_start(&scene->fade, 1.0f, 0.5f, 30, 0);

    blur = &scene->blurs[0];
    blur->onFinish = 0;
    blur->start = 80;
    blur->delay = 35;
    blur->end = 0;
    effect_screen_blur_start(blur, 28);

    blur = &scene->blurs[1];
    blur->onFinish = 0;
    blur->start = 80;
    blur->delay = 102;
    blur->end = 40;
    effect_screen_blur_start(blur, 76);

    shake = &scene->shakes[0];
    effect_screen_shake_start(shake, 76);
    shake->curve[0][1] = shake->curve[0][0] = 1.0f;
    shake->delay = 102;
    shake->flags |= 3;
    shake->curve[1][0] = 4.0f;
    shake->curve[1][2] = 0.0f;
    shake->curve[1][1] = 4.0f;
    shake->curve[0][2] = 0.0f;
}
