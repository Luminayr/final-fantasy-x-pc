#include "model_particle_scene.h"
#include "ovl_resident.h"
#include "vu0.h"
#include "p8_api.h"
#include "hellfire_particles.h"

extern struct P8PppMgr g_particle_mgr[];
extern ParticleScene9607 *g_scene_work;

void hellfire_darken_focus_start(void)
{
    Sg_SetFocus(0, 0x10000);
    Sg_SetFocus(1, 0x20000);
    effect_screen_fade_gray_start(g_scene_work->effect, 1.0f, 0.5f, 0x1E, 0);
}

void hellfire_ifrit_leap_init(void)
{
    ParticleScene9607 *scene = g_scene_work;
    scene->sourceVelocity[0] = 0.0f;
    scene->sourceVelocity[1] = -6.0f;
    scene->sourceVelocity[2] = 0.0f;
    scene->sourceVelocity[3] = 0.0f;
    scene->sourceAcceleration[0] = 0.0f;
    scene->sourceAcceleration[1] = 0.1f;
    scene->sourceAcceleration[2] = 0.0f;
    scene->sourceAcceleration[3] = 0.0f;
}

void hellfire_ifrit_leap_update(void)
{
    ParticleScene9607 *scene = g_scene_work;
    scene->sourceVelocity[1] += scene->sourceAcceleration[1];
    scene->source[1] += scene->sourceVelocity[1];
}

void hellfire_ifrit_dive_init(void)
{
    ParticleScene9607 *scene = g_scene_work;
    scene->source[1] = scene->start[1] - 60.0f;
    scene->sourceVelocity[1] = -2.0f;
    scene->sourceAcceleration[1] = 0.06666660f;
    scene->sourceVelocity[2] = 0.0f;
    scene->sourceVelocity[3] = 0.0f;
    scene->sourceAcceleration[0] = 0.0f;
    scene->sourceAcceleration[2] = 0.0f;
    scene->sourceAcceleration[3] = 0.0f;
    scene->sourceVelocity[0] = 0.0f;
}

void hellfire_front_flame_start(void)
{
    ParticleScene9607 *scene = g_scene_work;
    particle_mgr_start(g_particle_mgr, &scene->startModel, HELLFIRE_PARTICLE_FRONT_FLAME, 0.12f, 0, 0, 0);
    MMI_COPY_VEC_A3(scene->startModel.position, scene->start);
    scene->startModel.heading = scene->heading;
    scene->startModel.position[1] -= 1.0f;
}
