#include "common.h"

#include "ovl_resident.h"
extern s32 g_effect_id;
extern s32 g_ready_sent;
extern struct Oef2Hdr D_01B13FE0;
extern u8 g_se_oef2_data[];

extern void effect_targets_init_battle(HOST_ONLY(s32 effectId)); /* the original leaves the argument out; a0 still holds it */
extern void effect_save_screen_color(void);
extern void effect_task_pool_init(void);
extern void effect_list_pool_init(void);
extern void hellfire_face_map_center(void);
extern void effect_tex_clut_cue_range(void *, u16, u16);
extern void effect_sound_cue_range(void *, s32, s32);

s32 hellfire_effect_init(s32 a0)
{
#include "shared/func_01B01500_09351_body.inc.c"
}
