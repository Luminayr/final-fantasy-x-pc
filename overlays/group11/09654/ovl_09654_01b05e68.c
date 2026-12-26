/* Effect 09654 (Zanmato, short): the picture over the screen, and the two ways in which the scene gets bright again:
 * with a grey fade or with a white flash. */
#include "common.h"
#include "externs.h"
#include "zanmato_particles.h"

extern PairedScene *g_scene;
extern void zanmato_screen_overlay_sync_cam(P8PObj *);

void zanmato_screen_overlay_start(void)
{
    P8PObj *overlay = &g_scene->particles.objects[2];
    float scale = effect_camera_get_depth_scale() * 0.0005f;

    particle_mgr_start(&g_particle_mgr, overlay, ZANMATO_PARTICLE_SHORT_OVERLAY, scale, 0, 0, 0);
    overlay->mode = 2;
    overlay->on_tick = zanmato_screen_overlay_sync_cam;
}

void zanmato_screen_fade_out_start(void)
{
    PairedScene *scene = g_scene;
    ColorTrack *flash = &scene->effects.screen.flashes[2];

    flash->start[3] = 0x80;
    flash->start[2] = 0x80;
    flash->start[1] = 0x80;
    flash->start[0] = 0x80;
    flash->end[0] = 0x80;
    flash->end[1] = 0x80;
    flash->end[2] = 0x80;
    flash->end[3] = 0;
    flash->delay = 40;
    flash->blend = 0x48;
    flash->fix = 0;
    effect_color_flash_start(flash, 20);
    effect_screen_fade_gray_start(&scene->effects.screen.fades[2], 0.5f, 1.0f, 30, 110);
}

void zanmato_finisher_flash_start(void)
{
    PairedScene *scene = g_scene;
    ColorTrack *flash = &scene->effects.screen.flashes[2];

    flash->end[2] = 0xFF;
    flash->end[1] = 0xFF;
    flash->end[0] = 0xFF;
    flash->end[3] = 0x80;
    flash->blend = 0x48;
    flash->start[3] = 0;
    flash->start[2] = 0;
    flash->start[1] = 0;
    flash->start[0] = 0;
    flash->fix = 0;
    flash->delay = 20;
    effect_color_flash_start(flash, 30);
    flash->hold = 1;

    flash = &scene->effects.screen.flashes[3];
    flash->start[2] = 0xFF;
    flash->start[1] = 0xFF;
    flash->start[0] = 0xFF;
    flash->start[3] = 0x80;
    flash->blend = 0x48;
    flash->end[3] = 0;
    flash->end[2] = 0;
    flash->end[1] = 0;
    flash->end[0] = 0;
    flash->fix = 0;
    flash->delay = 51;
    effect_color_flash_start(flash, 30);

    effect_screen_fade_gray_start(&scene->effects.screen.fades[2], 0.5f, 1.0f, 30, 40);
}
