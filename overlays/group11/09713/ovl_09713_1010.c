#include "common.h"
#include "ovl_resident.h"
#include "p8_api.h"

extern float g_path_points[10][4];
extern float g_path_point_index;
extern float g_path_frames;
extern float g_path_paused;
extern int g_effect_frame;
extern float g_path_t;
extern float g_spirit_path_pos[];
extern float g_path_spline_table[];
extern char g_msg_s1_path2_init[];

extern void effect_debug_pad_transform_step(float *, s32 *, float *, float, int, float);
extern void effect_debug_draw_point(float *, float);
extern void op_spline_xyz(void *, float, void *, void *, int);

int yu_yevon_s1_path2_init(void)
{
    effect_debug_log(g_msg_s1_path2_init, g_effect_frame);
    op_spline_xyz_table(g_path_spline_table, g_path_points[0], 3);
    g_path_t = 0.0f;
    return 1;
}

#define SHARED_FN yu_yevon_s1_path2_update
#include "shared/func_01B00E58_09713.inc.c"
#undef SHARED_FN
