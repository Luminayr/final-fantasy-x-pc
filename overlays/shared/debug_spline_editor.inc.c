/* 09418, 09525: the debug editor of a spline. The first pad moves one of its points, the lines are drawn with the packets of
 * effect_debug_line_pkt.inc.c. The includer declares effect_debug_pad_transform_ctrl. */
#include "common.h"
#include "ffx/int64.h"

#include "ovl_resident.h"
#include "clip_vert.h"


extern float g_pppCameraMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern u16 g_debug_pad_held;
extern u16 g_debug_pad_trig;
extern u8 g_debug_move_mode;
extern int g_debug_spline_point_index;
extern char g_msg_vec4_entry[];
extern char g_msg_spline_point[];
extern u8 g_debug_spline_packet_buf[];
extern u_long128 g_debug_cursor_pos;

extern void sceVu0DivVectorXYZ(void *dst, const void *src, float divisor);
extern int printf(const char *, ...);
extern void effect_debug_line_pkt_alloc(void);
extern void effect_debug_line_pkt_free(void);
extern void effect_debug_emit_line_xy(u32, u32, u32, u32, u64);
extern void vu0_ftoi4_xy(s32 *, float *);

void debug_draw_subdivided_line(void *mtx, float *from, float *to, u64 rgba)
{
    float cur[4];
    float step[4];
    float proj[4];
    ClipVert vcur;
    ClipVert vprev;
    int i;

    step[0] = (to[0] - from[0]) * 0.125f;
    step[1] = (to[1] - from[1]) * 0.125f;
    step[2] = (to[2] - from[2]) * 0.125f;
    cur[0] = from[0];
    cur[1] = from[1];
    cur[2] = from[2];
    cur[3] = 1.0f;
    effect_debug_line_pkt_alloc();
    i = 9;
    do {
        float w;
        sceVu0ApplyMatrix(proj, mtx, cur);
        w = proj[3];
        if (w > 0.0f) {
            sceVu0DivVectorXYZ(proj, proj, w);
            if (sceVu0ClipScreen(proj) == 0) {
                vu0_ftoi4_xy(&vcur.x, proj);
                vcur.f10 = proj[3];
                vcur.clipped = 0;
            } else {
                vcur.clipped = 1;
            }
        } else {
            vcur.clipped = 1;
        }
        if (i != 9 && vcur.clipped == 0 && vprev.clipped == 0) {
            effect_debug_emit_line_xy(vprev.x, vprev.y, vcur.x, vcur.y, rgba);
        }
        i--;
        vprev = vcur;
        cur[0] += step[0];
        cur[1] += step[1];
        cur[2] += step[2];
    } while (i != 0);
    effect_debug_line_pkt_free();
}

void debug_draw_axis_cross(void)
{
    float pts[6][4];
    float mtx[16];
    float *p = (float *)&g_debug_cursor_pos;

    pts[0][0] = pts[1][0] = pts[2][0] = pts[3][0] = pts[4][0] = pts[5][0] = p[0];
    pts[0][1] = pts[1][1] = pts[2][1] = pts[3][1] = pts[4][1] = pts[5][1] = p[1];
    pts[0][2] = pts[1][2] = pts[2][2] = pts[3][2] = pts[4][2] = pts[5][2] = p[2];
    pts[0][0] -= 50.0f;
    pts[1][0] += 50.0f;
    pts[2][1] -= 50.0f;
    pts[3][1] += 50.0f;
    pts[4][2] -= 50.0f;
    pts[5][2] += 50.0f;
    sceVu0MulMatrix(mtx, g_pppScreenMatrix, g_pppCameraMatrix);
    debug_draw_subdivided_line(mtx, pts[0], pts[1], 0x3F800000FF8080FFULL);
    debug_draw_subdivided_line(mtx, pts[2], pts[3], 0x3F800000FF80FF80ULL);
    debug_draw_subdivided_line(mtx, pts[4], pts[5], 0x3F800000FF80FFFFULL);
}

void debug_print_vec4_array(float (*m)[4], int n)
{
    int i;

    for (i = 0; i < n; i++, m++) {
        printf(g_msg_vec4_entry, (*m)[0], (*m)[1], (*m)[2], (*m)[3], i);
    }
}

#define SPLINE_INIT_LINE debug_spline_init_linear
#include "spline_line.inc.c"
#undef SPLINE_INIT_LINE

void debug_spline_editor_update(float *table, u_long128 *pts, int n)
{
    float mtx[16];
    u_long128 *cur = &pts[g_debug_spline_point_index];

    g_debug_cursor_pos = *cur;
    effect_debug_pad_transform_ctrl((float *)&g_debug_cursor_pos, 0, 0);
    if (g_debug_pad_held != 0) {
        if (g_debug_pad_trig & 0x100) {
            debug_print_vec4_array((float (*)[4])pts, n);
        } else if (g_debug_move_mode < 2) {
            if (g_debug_pad_trig & 2) {
                g_debug_spline_point_index++;
                if (g_debug_spline_point_index >= n) {
                    g_debug_spline_point_index = 0;
                }
            reload:
                cur = &pts[g_debug_spline_point_index];
                g_debug_cursor_pos = *cur;
            } else if (g_debug_pad_trig & 1) {
                g_debug_spline_point_index--;
                if (g_debug_spline_point_index < 0) {
                    g_debug_spline_point_index = n - 1;
                }
                goto reload; /* goto: shared point-reload tail with previous branch */
            }
        }
        *cur = g_debug_cursor_pos;
        printf(g_msg_spline_point, ((float *)cur)[0], ((float *)cur)[1], ((float *)cur)[2]);
        op_spline_xyz_table(table, (float *)pts, n);
    }
    debug_draw_axis_cross();
    sceVu0MulMatrix(mtx, g_pppScreenMatrix, g_pppCameraMatrix);
    op_spline_draw_path3((float *)pts, table, n, mtx, g_debug_spline_packet_buf);
}
