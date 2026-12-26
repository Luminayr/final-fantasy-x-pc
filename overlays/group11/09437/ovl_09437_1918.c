/* Effect 09437 (Blitz Ace): the input of the overdrive in the middle of the scene. The script waits 10 frames, opens
 * the window for the player's input, waits until it is closed and then 10 frames more. A function that draws over the
 * picture runs all the time. At the end it is taken away, and the result for the first target is read. */
#include "effect_script.h"
#include "common.h"
#include "ffx/op_timed.h"
#include "ovl_resident.h"
#include "externs.h"
#include "limit_window_stages.h"

extern s32 g_limit_fade_timer;
extern s32 g_limit_stage;
extern s32 g_limit_mode;
extern s32 g_framebuffer_captured;

extern int MsEffectLimitStart(s32, s32);
extern int MsEffectLimitSync(s32);
extern void effect_limit_overlay_draw(void *, void *);

void effect_limit_overlay_init(void) {
    g_limit_fade_timer = 10;
    g_limit_stage = LIMIT_WINDOW_FADES_IN;
    g_framebuffer_captured = 0;
    g_limit_draw_hook_id = op_func_after_ot3d_set(effect_limit_overlay_draw, 0, 0, 0);
}

void effect_limit_overlay_step(EffectScript *script) {
    s32 caster_id = effect_target_get_chr_id(-1);

    switch (g_limit_stage) {
    case LIMIT_WINDOW_FADES_IN:
        g_limit_fade_timer--;
        if (g_limit_fade_timer <= 0) {
            MsEffectLimitStart(caster_id, 0);
            g_limit_stage = LIMIT_WINDOW_RUNS;
        }
        break;
    case LIMIT_WINDOW_RUNS:
        if (MsEffectLimitSync(caster_id) >= 0) {
            g_limit_fade_timer = 0;
            g_limit_stage = LIMIT_WINDOW_FADES_OUT;
        }
        break;
    case LIMIT_WINDOW_FADES_OUT:
        g_limit_fade_timer++;
        if (g_limit_fade_timer >= 10) {
            g_limit_stage = LIMIT_WINDOW_DONE;
            script->state = EFFECT_SCRIPT_RUNNING;
        }
        break;
    }
}

void effect_limit_overlay_free(void) {
    Sg_SetPause(0);
    op_func_after_ot3d_free(g_limit_draw_hook_id);
    g_limit_draw_hook_id = -1;
    g_limit_mode = MsGetDamageLimit(g_effect_id, effect_target_get_chr_id(0));
}
