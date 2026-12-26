/* Vector and matrix helpers of the overlays that were compiled with gcc 2.96 (09473, 09487, 09574,
 * 09575, 09706, 09730). The two look functions differ from vector_helpers.inc.c. */
#include "common.h"
#include "ovl_vec_helpers.h"
#include "ovl_resident.h"
#include "types/TtVec.h"

extern float g_look_dir_up[4];
extern float g_look_at_up[4];

void mtx_normalize_3x3(float *m)
{
    sceVu0Normalize(m, m);
    sceVu0Normalize(m + 4, m + 4);
    sceVu0Normalize(m + 8, m + 8);
}

void chr_get_elem_mtx_normalized(void *chr, int bone, float *m)
{
    Ch_ElemGetMatrix(chr, bone, m);
    mtx_normalize_3x3(m);
}

void mtx_copy_z_axis(float *dst, float *src)
{
    sceVu0CopyVector(dst, src + 8);
}

void mat4_copy_row2(float *dst, float *src)
{
    sceVu0CopyVector(dst, src + 8);
}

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
    TtVec up = *(const TtVec *)g_look_dir_up;

    sceVu0Normalize(z, dir);
    sceVu0OuterProduct(x, &up, z);
    sceVu0OuterProduct(y, z, x);
    sceVu0Normalize(x, x);
    sceVu0Normalize(y, y);
    m[3] = 0;
    ((u_long128 *)m)[3] = 0;
    m[0] = x[0]; m[1] = x[1]; m[2] = x[2];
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
    m[3] = 0;
    ((u_long128 *)m)[3] = 0;
    m[0] = x[0]; m[1] = x[1]; m[2] = x[2];
    m[4] = y[0]; m[5] = y[1]; m[6] = y[2]; m[7] = 0;
    m[8] = z[0]; m[9] = z[1]; m[10] = z[2]; m[11] = 0;
    m[15] = 1.0f;
}
