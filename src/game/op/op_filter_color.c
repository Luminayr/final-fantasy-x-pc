/* Korean frame filter. op_filter_frame processes a GS tile in place in groups of four RGBA pixels. */
#ifdef FFX_TARGET_INTL
#include "vu0.h"

/* RGB to luma and two chroma components. The filter keeps Y and alpha. */
float g_OpFilterColorMatrix[4][4] __attribute__((aligned(16))) = {
    {0.299f, -0.1686f,  0.4998f, 0.0f},
    {0.587f, -0.3311f, -0.4185f, 0.0f},
    {0.114f,  0.4997f, -0.0813f, 0.0f},
    {0.0f,    0.0f,     0.0f,    1.0f}
};

/* The companion transform maps luma and chroma back to RGB. */
float g_OpFilterInverseMatrix[4][4] __attribute__((aligned(16))) = {
    {1.0f,    1.0f,     1.0f,   0.0f},
    {0.0f,   -0.3444f,  1.733f, 0.0f},
    {1.4026f,-0.7114f,  0.0f,   0.0f},
    {0.0f,    0.0f,     0.0f,   1.0f}
};

/* Blend each RGB channel towards luma * tint / 128, then scale by brightness. */
void op_filter_color(void *dst, void *src, int count, u32 tint, float blend, float brightness)
{
    Vu0Vec matrix[4];
    Vu0Vec scale = vu0m_scalev(vu0m_itofv(vu0m_unpack_u8x4(tint), 0, 4), 1.0f / 128.0f, 3);
    int i, k;

    vu0m_load4(matrix, g_OpFilterColorMatrix);
    for (i = 0; i < count; i++) {
        Vu0Vec pixel = vu0m_itofv(vu0m_unpack_u8x4(((u32 *)src)[i]), 0, 4);
        Vu0Vec result = vu0m_xform(matrix, pixel.f[0], pixel.f[1], pixel.f[2], pixel.f[3]);
        float y = result.f[0];

        for (k = 0; k < 3; k++) {
            float delta = y * scale.f[k] - pixel.f[k];
            result.f[k] = (pixel.f[k] + delta * blend) * brightness;
        }
        ((u32 *)dst)[i] = vu0m_pack_color(result);
    }
}
#endif
