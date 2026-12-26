#include "common.h"
#include "ffx/oef2.h"
#include "externs.h"
#include "reels_slot.h"

extern ReelsSlot g_reels_slot;
extern Oef2Hdr g_tex_se_oef2_data;

extern s32 reels_slot_get_symbol(Reel *);
extern void effect_gs_set_test_always(void);
extern void effect_gs_restore_test(void);
extern void reels_slot_draw_reel(Reel *, s32, s32);

/* From 0, with `frames` left, to `full` at the end. */
static inline s32 fade_in_alpha(s32 full, s32 left, s32 frames)
{
    return ((frames - left) * full) / frames;
}

void reels_slot_draw_result_strip(ReelGroup *group, s32 x, s32 y) {
    s32 i;
    s32 alpha;
    Reel *reel;
    s32 symbolX = x;
    s32 symbolY = y << 4;

    if (group->strip_fade_timer > 0) {
        group->strip_fade_timer--;
    }

    alpha = fade_in_alpha(128, group->strip_fade_timer, 8);
    reel = group->reels;
    for (i = 0; i < 3; i++, reel++) {
        s32 symbol = reels_slot_get_symbol(reel);
        reels_slot_draw_symbol(symbol, symbolX, symbolY, 0x28, 0x19, 0x80, alpha);
        symbolX += 0x28;
    }

    reels_slot_draw_frame_border(x - 2, y - 2, 0x7C, 0x1D, 0x40, 0x20, alpha);
}

void reels_slot_draw(void *unused1, void *unused2) {
    ReelsSlot *slot = &g_reels_slot;
    ReelGroup *group;
    s32 i, j;

    for (i = 0xC; i < 0x17; i++) {
        op_oef2_texture_load(op_oef2_a_get(&g_tex_se_oef2_data, OEF2_TABLE_TEXTURES, i), 0);
        op_oef2_clut_load(op_oef2_a_get(&g_tex_se_oef2_data, OEF2_TABLE_CLUTS, i), 0);
    }

    effect_gs_set_test_always();

    group = slot->groups;
    for (i = 0; i < slot->count; i++, group++) {
        if (group->visible == 1) {
            Reel *reel = group->reels;
            for (j = 0; j < 3; j++) {
                reels_slot_draw_reel(reel++, group->reels_x + j * 0x3F, group->reels_y);
            }
        }
    }

    group = slot->groups;
    for (i = 0; i < slot->count - 1; i++) {
        if (i < slot->cur_idx) {
            reels_slot_draw_result_strip(group, 0x41 + i * 0x82, 0x4E);
        }
        group++;
    }

    effect_gs_restore_test();
}
