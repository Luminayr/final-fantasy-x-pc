#include "p8_effects.h"
#include "p8_particle_setup.h"
/* 09148 effect initializer (608 B). */

extern u8 g_ovl_buf[];
extern u8 g_ovl_res[];
extern u8 g_ovl_dat_0040[];
extern u8 effect_apply_damage_all[];
extern u8 g_ovl_dat_0590[];
extern int g_ovl_tbl[];
extern void *g_ovl_ptr_4920;
extern void *g_ovl_ptr_4924;
extern P8PppMgr g_ovl_mgr;
extern P8PObj g_ovl_ctx[];
extern P8Fade g_ovl_fade[];

extern void particle_mgr_init(void *, void *, void *, int);
extern int effect_target_get_model_id(int);
extern void particle_mgr_start(void *, void *, int, int, int, void *, float);
extern void effect_target_get_pos(int, void *, int);
extern float effect_target_get_ground_y(int);
extern void effect_sound_seq_init(void *, void *, void *);
extern void effect_screen_fade_gray_start(P8Fade *, float, float, int, int);
extern void effect_set_map_color_mod(int);
extern P8Task *effect_task_alloc(void *);
extern void effect_task_enqueue(P8Task *);
extern void effect_poll_particles_and_terminate(P8Task *);

int flare_scene_init(void)
{
    u8 *p = g_ovl_buf;
    P8PppMgr *mgr = &g_ovl_mgr;
    P8PObj *ctx;
    P8Fade *fade;
    int id;
    int mode = 7;
    int *tbl;
    u8 *q;

    g_ovl_ptr_4924 = p + 0x40000;
    g_ovl_ptr_4920 = p;
    mgr->cfg = P8ParticleConfig(g_ovl_res, 0);
    particle_mgr_init(mgr, g_ovl_dat_0040, g_ovl_ptr_4920, 0x40000);
    id = effect_target_get_model_id(0);
    for (tbl = g_ovl_tbl; *tbl != -1; tbl++) {
        if (*tbl == id) {
            mode = 5;
            break;
        }
    }
    ctx = g_ovl_ctx;
    particle_mgr_start(mgr, ctx, 0, 0, 30, effect_apply_damage_all, 0.4f);
    effect_target_get_pos(0, &ctx->trans.v.x, mode);
    if (id == 4215 || id == 4440 || id == 4441 || id == 4442) {
        ctx->trans.v.y = effect_target_get_ground_y(-1);
    }
    ctx->trans.v.y -= 0.5f;
    q = p + 0x140000;
    effect_sound_seq_init(q, g_ovl_res, g_ovl_dat_0590);
    ctx->attachment = q;
    fade = g_ovl_fade;
    effect_screen_fade_gray_start(&fade[0], 1.0f, 0.33f, 8, 0);
    fade[0].end[0] = 0.45f;
    effect_screen_fade_gray_start(&fade[1], 0.33f, 1.0f, 16, 69);
    fade[1].start[0] = 0.45f;
    effect_set_map_color_mod(1);
    effect_task_enqueue(effect_task_alloc(effect_poll_particles_and_terminate));
    return 0;
}
