/* 09525: loads the textures and sounds of a file. The other two functions are a debug aid: they copy a piece of
 * memory and report later which words have changed. */
#include "common.h"

#include "ovl_resident.h"
extern u32 *g_mem_snapshot_top;
extern u32 *g_mem_snapshot_end;
extern u32 *g_mem_snapshot_wk;
extern char g_msg_top_end_wk[];
extern char g_msg_str[];
extern char g_msg_find_error_mem[];

void oef2_cue_tex_and_sound_100(struct Oef2Hdr *res)
{
    op_oef2_set2(res);
    op_oef2_tex_clut_cue_multi(res, 0, 1000, 0x100);
    op_oef2_sound_cue_multi(res, 0, 1000, 0x100);
}

void debug_mem_snapshot_save(u32 *src, u32 *end, u32 *dst)
{
    g_mem_snapshot_top = src;
    g_mem_snapshot_end = end;
    g_mem_snapshot_wk = dst;
    printf(g_msg_top_end_wk, src, end, dst);
    while (src < end) {
        *dst++ = *src++;
    }
}

void debug_mem_snapshot_diff(int withText)
{
    u32 *current = g_mem_snapshot_top;
    u32 *end = g_mem_snapshot_end;
    u32 *saved = g_mem_snapshot_wk;

    while (current < end) {
        if (*saved != *current) {
            if (withText != 0) {
                printf(g_msg_str);
            }
            printf(g_msg_find_error_mem, current, *saved, *current);
        }
        current++;
        saved++;
    }
}
