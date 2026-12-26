/* Effect 09643 (short summon scene): the caster lands, with dust, impact, blur and a shake of the screen. */
#include "blur_track.h"
#include "particle_shake.h"
#include "model_trail.h"
#include "common.h"
#include "vu0.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern u8 *g_scene_work;
extern P8PppMgr g_particle_mgr;

void effect_set_map_draw_group2(int on);

#define SHARED_FN bahamut_summon_landing_impact_start
#define SHARED_S1 g_scene_work
#define SHARED_S2 particle_mgr_free
#define SHARED_S3 &g_particle_mgr
#define SHARED_S4 vec3_add_rotated_offset
#define SHARED_S5 effect_target_make_scale_rot_mtx
#define SHARED_S6 particle_mgr_start
#define SHARED_S7 effect_screen_blur_start
#define SHARED_S8 effect_screen_shake_start
#define SHARED_S9 effect_set_map_draw_group2
#include "shared/func_01B035E0_09212.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4
#undef SHARED_S5
#undef SHARED_S6
#undef SHARED_S7
#undef SHARED_S8
#undef SHARED_S9
