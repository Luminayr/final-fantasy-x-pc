/* Points of a straight line from (x0, y0, z0) to (x1, y1, z1), and the spline table for them.
 * The includer defines SPLINE_INIT_LINE, the name of the function, and declares op_spline_xyz_table. */
void SPLINE_INIT_LINE(float *table, float (*points)[4], int count,
                      float x0, float y0, float z0,
                      float x1, float y1, float z1)
{
    int i;
    float (*point)[4] = points;

    for (i = 0; i < count; i++, point++) {
        float t = (float)i / (float)(count - 1);
        (*point)[0] = x0 + (x1 - x0) * t;
        (*point)[1] = y0 + (y1 - y0) * t;
        (*point)[2] = z0 + (z1 - z0) * t;
        (*point)[3] = 1.0f;
    }
    op_spline_xyz_table(table, points[0], count);
}
