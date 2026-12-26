/* Vector and matrix helpers, first half of vector_helpers.inc.c; 09250 has them without the debug output.
 * VECTOR_HELPERS_COPY_ROW2 adds mat4_copy_row2. */
#include "common.h"
#include "ovl_vec_helpers.h"
#include "ovl_resident.h"
#include "types/TtVec.h"

extern float g_look_at_up[4];

void mtx_copy_z_axis(float *dst, float *src)
{
    sceVu0CopyVector(dst, src + 8);
}

#ifdef VECTOR_HELPERS_COPY_ROW2 /* 09755 only */
void mat4_copy_row2(float *dst, float *src)
{
    sceVu0CopyVector(dst, src + 8);
}
#endif

void vec3_random_unit(float *v)
{
    OVL_VEC3_RANDOM_UNIT_BODY(v);
}

void mtx_make_scale_uniform(float *m, float scale)
{
    sceVu0UnitMatrix(m);
    m[10] = scale;
    m[5] = scale;
    m[0] = scale;
}

void vec4_swap(float *a, float *b)
{
    float tmp[4];

    sceVu0CopyVector(tmp, a);
    sceVu0CopyVector(a, b);
    sceVu0CopyVector(b, tmp);
}

void mtx_look_dir(float *m, float *dir)
{
    float x[4];
    float y[4];
    float z[4];
    TtVec up = *(const TtVec *)g_look_at_up;

    sceVu0Normalize(z, dir);
    sceVu0OuterProduct(x, &up, z);
    sceVu0OuterProduct(y, z, x);
    sceVu0Normalize(x, x);
    sceVu0Normalize(y, y);
    ((u_long128 *)m)[3] = 0;
    m[0] = x[0]; m[1] = x[1]; m[2] = x[2]; m[3] = 0;
    m[4] = y[0]; m[5] = y[1]; m[6] = y[2]; m[7] = 0;
    m[8] = z[0]; m[9] = z[1]; m[10] = z[2]; m[11] = 0;
    m[15] = 1.0f;
}

void mtx_look_at(float *m, float *from, float *to)
{
    float delta[4];
    float x[4];
    float y[4];
    float z[4];
    TtVec up = *(const TtVec *)g_look_at_up;

    sceVu0SubVector(delta, to, from);
    sceVu0Normalize(z, delta);
    sceVu0OuterProduct(x, &up, z);
    sceVu0OuterProduct(y, z, x);
    sceVu0Normalize(x, x);
    sceVu0Normalize(y, y);
    ((u_long128 *)m)[3] = 0;
    m[0] = x[0]; m[1] = x[1]; m[2] = x[2]; m[3] = 0;
    m[4] = y[0]; m[5] = y[1]; m[6] = y[2]; m[7] = 0;
    m[8] = z[0]; m[9] = z[1]; m[10] = z[2]; m[11] = 0;
    m[15] = 1.0f;
}
