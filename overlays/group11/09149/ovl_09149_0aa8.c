#include "p8_effects.h"
#include "p8_particle_setup.h"
/* 09149 effect initializer (396 B). */

extern u8 g_ovl_buf[];
extern u8 g_ovl_res[];
extern u8 g_ovl_dat_0040[];
extern u8 effect_apply_damage_all[];
extern u8 g_ovl_dat_05e0[];
extern void *g_ovl_ptr_4890;
extern void *g_ovl_ptr_4894;
extern P8PppMgr g_ovl_mgr;
extern P8PObj g_ovl_ctx[];
extern P8Fade g_ovl_fade[];

extern void particle_mgr_init(void *, void *, void *, int);
extern void particle_mgr_start(void *, void *, int, int, int, void *, float);
extern void effect_target_get_pos(int, void *, int);
extern void effect_sound_seq_init(void *, void *, void *);
extern void effect_screen_fade_gray_start(P8Fade *, float, float, int, int);
extern void effect_set_map_color_mod(int);
extern P8Task *effect_task_alloc(void *);
extern void effect_task_enqueue(P8Task *);
extern void effect_poll_particles_and_terminate(P8Task *);

int flare_uw_scene_init(void)
{
    u8 *p = g_ovl_buf;
    u8 *res = g_ovl_res;
    P8PppMgr *mgr = &g_ovl_mgr;
    P8PObj *ctx;
    P8Fade *fade;

    g_ovl_ptr_4890 = p;
    g_ovl_ptr_4894 = p + 0x40000;
    mgr->cfg = P8ParticleConfig(res, 0);
    particle_mgr_init(mgr, g_ovl_dat_0040, g_ovl_ptr_4890, 0x40000);
    ctx = g_ovl_ctx;
    particle_mgr_start(mgr, ctx, 0, 0, 30, effect_apply_damage_all, 0.4f);
    effect_target_get_pos(0, &ctx->trans.v.x, 5);
    p += 0x140000;
    effect_sound_seq_init(p, res, g_ovl_dat_05e0);
    ctx->attachment = p;
    fade = g_ovl_fade;
    effect_screen_fade_gray_start(&fade[0], 1.0f, 0.33f, 8, 0);
    fade[0].end[0] = 0.45f;
    effect_screen_fade_gray_start(&fade[1], 0.33f, 1.0f, 16, 69);
    fade[1].start[0] = 0.45f;
    effect_set_map_color_mod(1);
    effect_task_enqueue(effect_task_alloc(effect_poll_particles_and_terminate));
    return 0;
}
