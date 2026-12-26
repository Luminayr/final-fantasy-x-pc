/* Debug aid of 09574 and 09575 (Blaster): a line in the space of the scene, and the cross of axes at the debug
 * cursor. */
#include "common.h"
#include "ffx/int64.h"
#include "externs.h"

#include "ovl_resident.h"
#include "clip_vert.h"

extern float g_pppCameraMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern float g_debug_cursor_pos[4];

extern void effect_debug_emit_line_xyz(u32 x0, u32 y0, u32 z0, u32 x1, u32 y1, u32 z1, u64 rgba);
extern void vu0_ftoi4_xy(s32 *dst, float *src);
extern void sceVu0DivVectorXYZ(float *, float *, float);

#define DEBUG_LINE_EMIT effect_debug_emit_line_xyz
#include "effect_debug_draw_line_3d.inc.c"
#undef DEBUG_LINE_EMIT

#include "shared/func_01B04028_09142.inc.c"
