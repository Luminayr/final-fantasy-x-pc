#include "common.h"
#include "ovl_resident.h"
#include "p8_api.h"
#include "timed_effect.h"
#include "ffx/gs_image.h"
#include "ffx/oef2.h"
extern int sceGsSetDefLoadImage(GsLoadImage *, short, short, short, short, short, short, short);
extern int sceGsExecLoadImage(GsLoadImage *, void *);
extern GsStoreImage g_vram_store_images[2];
extern GsLoadImage g_vram_load_images[2];
extern TtRing g_tt_scene;
extern void *g_ppp_packet_buf, *g_vram_backup_1, *g_vram_backup_2;
extern struct Oef2Hdr *g_effect_oef2;
extern int g_title_draw_frame;
extern u8 *g_pppPacketPtr;

void title_vram_swap_draw_cb(void *unused0, void *unused1) {
    sceGsSetDefStoreImage(&g_vram_store_images[0], 0x2E00, 4, 0, 0, 0, 0x100, 0x100);
    FlushCache(0);
    sceGsExecStoreImage(&g_vram_store_images[0], g_vram_backup_1);
    sceGsSetDefStoreImage(&g_vram_store_images[1], 0x3200, 4, 0, 0, 0, 0x100, 0x100);
    FlushCache(0);
    sceGsExecStoreImage(&g_vram_store_images[1], g_vram_backup_2);
    { int frame = g_title_draw_frame; if (frame >= 302) {
        op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 1000, OEF2_USER_TIMED_EFFECT);
    } else {
        op_oef2_tex_clut_cue_multi(g_effect_oef2, 0, 14, OEF2_USER_TIMED_EFFECT);
    } }
    op_oef2_tex_clut_cue_trans(OEF2_USER_TIMED_EFFECT);
    op_oef2_tex_clut_ovl_trans(OEF2_USER_TIMED_EFFECT);
    op_oef2_tex_clut_ovl_clear(OEF2_USER_TIMED_EFFECT);
    op_zbuf_fill(0);
    g_pppPacketPtr = g_ppp_packet_buf;
    timed_effect_ring_update(&g_tt_scene);
    sceGsSetDefLoadImage(&g_vram_load_images[0], 0x2E00, 4, 0, 0, 0, 0x100, 0x100);
    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceGsExecLoadImage(&g_vram_load_images[0], g_vram_backup_1);
    sceGsSetDefLoadImage(&g_vram_load_images[1], 0x3200, 4, 0, 0, 0, 0x100, 0x100);
    FlushCache(0);
    sceGsSyncPath(0, 0);
    sceGsExecLoadImage(&g_vram_load_images[1], g_vram_backup_2);
    sceGsSyncPath(0, 0);
    g_title_draw_frame++;
}
