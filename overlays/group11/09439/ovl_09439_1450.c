/* The same in 5 overlays (units.json lists them), here for 09439 (Dragon Fang): the window for the input of the
 * overdrive. It fades in for 10 frames, runs until the input has a result and fades out for 10 frames; then the
 * script goes on. The last function ends the pause and keeps the result in g_limit_mode. */
#include "effect_script.h"
#include "common.h"
#include "ffx/op_timed.h"
#include "limit_window_stages.h"
#include "externs.h"
#include "p8_api.h"
#include "ovl_resident.h"

extern int g_limit_draw_hook_id;
extern int g_limit_stage;

void effect_limit_overlay_draw(void *, void *);
int MsEffectLimitStart(int, int);
int MsEffectLimitSync(int id);

void effect_limit_overlay_init(void)
{
    g_limit_fade_timer = 10;
    g_limit_stage = LIMIT_WINDOW_FADES_IN;
    g_framebuffer_captured = 0;
    g_limit_draw_hook_id = op_func_after_ot3d_set(effect_limit_overlay_draw, 0, 0, 0);
}

void effect_limit_overlay_step(EffectScript *script)
{
    int chrId = effect_target_get_chr_id(-1);

    switch (g_limit_stage) {
    case LIMIT_WINDOW_FADES_IN:
        if (--g_limit_fade_timer <= 0) {
            MsEffectLimitStart(chrId, 0);
            g_limit_stage = LIMIT_WINDOW_RUNS;
        }
        break;
    case LIMIT_WINDOW_RUNS:
        if (MsEffectLimitSync(chrId) >= 0) {
            g_limit_fade_timer = 0;
            g_limit_stage = LIMIT_WINDOW_FADES_OUT;
        }
        break;
    case LIMIT_WINDOW_FADES_OUT:
        if (++g_limit_fade_timer >= 10) {
            g_limit_stage = LIMIT_WINDOW_DONE;
            script->state = EFFECT_SCRIPT_RUNNING;
        }
        break;
    }
}

void effect_limit_overlay_free(void)
{
    Sg_SetPause(0);
    op_func_after_ot3d_free(g_limit_draw_hook_id);
    g_limit_draw_hook_id = -1;
    g_limit_mode = MsGetDamageLimit(g_effect_id, effect_target_get_chr_id(0));
}
