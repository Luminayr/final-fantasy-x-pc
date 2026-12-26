#include "common.h"
#include "ffx/int64.h"
#include "oef_texture.h"
#include "ovl_resident.h"
#include "externs.h"
#include "p8_api.h"


extern u8 *g_caster_mdc;
extern Oef2Hdr g_effect_oef2_data;

void boss_hsv_death_uv_shell_task(P8Task *task)
{
    float rootMatrix[16];
    float unitMatrix[16];
    BossHsvDeathWork *work = g_scene_work;
    s32 alpha;
    void *handle;
    u64 tex;
    float scroll;

    if (work->shellInFrames > 0) {
        work->shellInFrames--;
        alpha = ((work->shellInDuration - work->shellInFrames) * 80) / work->shellInDuration;
    } else {
        work->shellOutFrames--;
        alpha = (work->shellOutFrames * 80) / work->shellOutDuration;
    }

    scroll = work->shellScroll + 0.01f;
    work->shellScroll = scroll;
    if (scroll > 1.0f) {
        work->shellScroll = scroll - 1.0f;
    }

    effect_gs_set_overlay_blend_state();
    handle = effect_target_get_handle(-1);
    tex = oef2Texture(&g_effect_oef2_data, 7)->header.tex0;
    sceVu0UnitMatrix(unitMatrix);
    effect_target_get_root_mtx(-1, rootMatrix);
    mesh_draw_animated_uv(handle, g_caster_mdc, rootMatrix, unitMatrix, tex, 0.0f, work->shellScroll, alpha);
    effect_gs_restore_test_zbuf();

    if (work->shellOutFrames <= 0) {
        effect_task_free(task);
    }
}
