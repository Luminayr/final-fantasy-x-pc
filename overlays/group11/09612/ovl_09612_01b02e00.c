/* Effect 09612 (Summon): the caster drops from 120 units above the ground, 1.5 units per frame for 65 frames,
 * and is put down the rest of the way at once. The landing sets everything off at once, with delays: a particle after 21
 * frames, a shake after 22, a blur after 50 and a zoom blur after 118; the light comes back after 180. */
#include "particle_part_scene.h"

#include "vector_ops.h"
#include "ifrit_particles.h"
extern struct P8PppMgr g_particle_mgr_cfg2;
extern PartScene9612 *g_scene_work;

extern P8PObj *particle_mgr_start(void *, P8PObj *, int, float, int, int, P8PObjFn);
extern void effect_screen_blur_start(BlurTrack *, int);
extern void effect_screen_shake_start(ParticleShake *, int);
extern void effect_screen_fade_gray_start(P8Fade *, float, float, int, int);
extern void effect_zoom_blur_start(Burst *, int);

void dark_ifrit_summon_drop_prepare(void) {
    PartScene9612 *scene = g_scene_work;
    scene->position[1] = scene->origin[1] - 120.0f;
}

void dark_ifrit_summon_drop_step(void) {
    PartScene9612 *scene = g_scene_work;
    scene->position[1] += 1.5f;
}

void dark_ifrit_summon_landing_impact_start(void) {
    PartScene9612 *scene = g_scene_work;
    P8PObj *particle = &scene->parts.objects[7];
    BlurTrack *blur;
    ParticleShake *shake;
    Burst *impact;

    particle_mgr_start(&g_particle_mgr_cfg2, particle, IFRIT_PARTICLE_LANDING, 0.3f, 21, 0, 0);
    copy_vec(particle->trans.f, scene->origin);
    *(particle->rot.f + 1) = scene->yaw;
    *(particle->trans.f + 1) -= 2.0f;

    blur = &scene->blurs[1];
    scene->blurs[1].onFinish = 0;
    blur->start = 40;
    blur->end = 0;
    blur->delay = 50;
    scene->position[1] = scene->origin[1];
    effect_screen_blur_start(blur, 1);

    shake = &scene->shakes[1];
    effect_screen_shake_start(shake, 25);
    shake->flags |= 3;
    shake->delay = 22;
    shake->curve[0][0] = 1.0f;
    shake->curve[0][1] = 1.0f;
    shake->curve[1][0] = 4.0f;
    shake->curve[1][2] = 0.0f;
    shake->curve[1][1] = 4.0f;
    shake->curve[0][2] = 0.0f;

    impact = &scene->impact;
    impact->color[0] = 0x80;
    impact->color[1] = 0x80;
    impact->color[2] = 0x80;
    impact->color[3] = 0x40;
    impact->mode = 2;
    impact->target = -1;
    impact->phase = 0x5C;
    impact->timer = 0x76;
    impact->start = 0.0f;
    impact->scale = 0.05f;
    impact->end = 0.0f;
    effect_zoom_blur_start(impact, 48);

    effect_screen_fade_gray_start(&scene->fade, 0.5f, 1.0f, 16, 180);
}
