/* Effect 09559 (Delta Attack): loads the textures of both resource files of the scene. */
#include "common.h"

#include "ovl_resident.h"
#include "ffx/oef2.h"
extern Oef2Hdr g_init_texture_oef2_heap_buf;
extern Oef2Hdr g_init_texture_oef2_data;

void scene_cue_dual_oef2_textures(void) {
    Oef2Hdr *oef2;
    oef2 = &g_init_texture_oef2_heap_buf;
    op_oef2_set2(oef2);
    op_oef2_tex_clut_cue_multi(oef2, 0, 10, 256);
    oef2 = &g_init_texture_oef2_data;
    op_oef2_set2(oef2);
    op_oef2_tex_clut_cue_multi(oef2, 0, 10, 256);
}
