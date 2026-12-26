#include "common.h"
#include "yojimbo_scene.h"
#include "ovl_resident.h"


void yojimbo_summon_portal_close_fade(void) {
    int backColor[4];
    YojimboWork *work = g_scene;
    P8Fade *fade = &work->fade;

    effect_screen_fade_gray_start(fade, 0.0f, 0.3f, 75, 0);
    fade->start[3] = 0.0f;
    fade->end[3] = 1.0f;
    particle_mgr_free(&g_particle_mgr, &work->particles[8]);
    work->particles[1].trans.f[1] = work->origin.f[1];
    work->particles[0].trans.f[1] = work->origin.f[1];
    work->particles[7].trans.f[1] += 3000.0f;
    effect_get_saved_back_color(backColor);
    yiSetBackColor(backColor);
}
