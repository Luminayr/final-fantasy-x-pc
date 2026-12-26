/* Overlay 09609: Wakka's Reels, the step of the effect script with the overdrive window: it opens, the game with the
 * reels runs, it closes, and the script goes on. */
#include "effect_script.h"
#include "common.h"
#include "ffx/op_timed.h"
#include "ovl_resident.h"
#include "p8_api.h"

/* Values of g_limit_window_state. */
enum LimitWindowStep {
    LIMIT_WINDOW_FADE_IN = 0,
    LIMIT_WINDOW_OPENS = 1,
    LIMIT_WINDOW_RUN_REELS = 2,
    LIMIT_WINDOW_FADE_OUT = 3,
    LIMIT_WINDOW_DONE = 4
};

extern s32 g_reels_draw_hook_id;
extern s32 g_limit_draw_hook_id;
extern s32 g_limit_fade_timer;
extern s32 g_limit_window_state;
extern s32 g_framebuffer_captured;
extern s32 g_limit_window_visible;

extern void TOBtlInitWakkaLimitWindow(void);
extern void TOBtlOpenWakkaLimitWindow(void);
extern void TOBtlCloseWakkaLimitWindow(void);
extern s32 TOBtlGetWakkaLimitWindowStatus(void);
extern void reels_limit_window_draw(void *unused1, void *unused2);
extern void reels_slot_start(void);
extern s32 reels_slot_update(void);

void reels_limit_window_init(void) {
    g_limit_window_state = LIMIT_WINDOW_FADE_IN;
    g_framebuffer_captured = 0;
    g_limit_window_visible = 0;
    g_limit_fade_timer = 10;
    g_limit_draw_hook_id = op_func_after_ot3d_set(reels_limit_window_draw, 0, 0, 0);
    Sg_SetFocus(0, 0);
    Sg_SetFocus(1, 0);
}

void reels_limit_window_step(EffectScript *script) {
    effect_target_get_chr_id(-1);
    switch (g_limit_window_state) {
    case LIMIT_WINDOW_FADE_IN:
        g_limit_fade_timer--;
        if (g_limit_fade_timer <= 0) {
            TOBtlInitWakkaLimitWindow();
            TOBtlOpenWakkaLimitWindow();
            g_limit_window_visible = 1;
            g_limit_window_state = LIMIT_WINDOW_OPENS;
        }
        break;
    case LIMIT_WINDOW_OPENS:
        if (TOBtlGetWakkaLimitWindowStatus() == 1) {
            reels_slot_start();
            g_limit_window_state = LIMIT_WINDOW_RUN_REELS;
        }
        break;
    case LIMIT_WINDOW_RUN_REELS:
        if (reels_slot_update() == 1) {
            TOBtlCloseWakkaLimitWindow();
            g_limit_window_visible = 0;
            g_limit_fade_timer = 0;
            g_limit_window_state = LIMIT_WINDOW_FADE_OUT;
        }
        break;
    case LIMIT_WINDOW_FADE_OUT:
        g_limit_fade_timer++;
        if (g_limit_fade_timer >= 10) {
            g_limit_window_state = LIMIT_WINDOW_DONE;
            script->state = EFFECT_SCRIPT_RUNNING;
        }
        break;
    case LIMIT_WINDOW_DONE:
        break;
    }
}

void reels_limit_window_free(void) {
    Sg_SetPause(0);
    op_func_after_ot3d_free(g_limit_draw_hook_id);
    g_limit_draw_hook_id = -1;
}

void overdrive_reel_reset(void) {
    g_reels_draw_hook_id = -1;
    effect_overdrive_slot_reset();
}
