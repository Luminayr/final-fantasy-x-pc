/* Yu Yevon: moves g_spirit_path_pos one frame along the spline through ten points, unless the path is paused. Returns
 * 0 at the end of the path. The debug calls show the points and let the pad move the chosen one. Two functions of
 * 09713; the includer defines SHARED_FN and declares the types and externs. */
int SHARED_FN(void)
{
    int i;

    g_path_point_index = (g_path_point_index < 0.0) ? 0.0f : ((g_path_point_index > 9.0) ? 9.0f : g_path_point_index);
    for (i = 0; i < 10; i++) {
        effect_debug_draw_point(g_path_points[i], 20.0f);
    }
    effect_debug_pad_transform_step(g_path_points[(int)g_path_point_index], 0, 0, 1.0f, 0, 0.0f);
    op_spline_xyz(&g_spirit_path_pos, g_path_t, g_path_points, &g_path_spline_table, 3);
    if (g_path_paused == 0.0f) {
        g_path_t += 1.0f / g_path_frames;
    }
    if (g_path_t > 1.0) {
        return 0;
    }
    return 1;
}
