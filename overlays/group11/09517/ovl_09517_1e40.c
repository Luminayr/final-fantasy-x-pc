#include "scene.h"
#include "p8_api.h"

extern void giga_graviton_uv_shell_task(P8Task *);

extern void Sg_FadeOutW(int);
extern int particle_mgr_free_all(void *);

void giga_graviton_start_shell_and_lights(void)
{
    float color[4];
    float direction[2];
    GigaGravitonWork *w = g_scene_work;
    LightMgr *lights = &w->lights;

    particle_mgr_start(&g_particle_mgr, &w->sphere, 0, 0.15f, 0, 0, 0);
    effect_target_get_pos(-1, &w->sphere.trans, 0);
    w->sphere.rot.f[1] = effect_target_get_yaw(-1);
    w->sphere.offset.f[2] = -50.0f;

    color[0] = color[1] = color[2] = 0.0f;
    effect_light_mgr_set_color(lights, 3, color, 30);

    direction[1] = 0.0f;
    direction[0] = 2.268928f;
    effect_light_mgr_set_dir(lights, 2, direction, 100);

    color[2] = color[1] = color[0] = 0.0f;
    effect_light_mgr_set_color(lights, 0, color, 100);
    effect_light_mgr_set_color(lights, 1, color, 100);

    color[0] = 1.3f;
    color[1] = 1.3f;
    color[2] = 1.3f;
    effect_light_mgr_set_color(lights, 2, color, 100);

    effect_screen_fade_gray_start(&w->fades[0], 1.0f, 0.5f, 60, 0);
    effect_task_enqueue(effect_task_alloc(giga_graviton_uv_shell_task));
}

void giga_graviton_white_flash(void)
{
    ColorTrack *flash = &g_scene_work->flash;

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
    effect_color_flash_start(flash, 20);
}

void giga_graviton_fade_out_white(void)
{
    Sg_FadeOutW(100);
}

void giga_graviton_apply_damage_and_clear(void)
{
    effect_apply_damage(-5, 0);
    particle_mgr_free_all(&g_particle_mgr);
}
