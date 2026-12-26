READ_BUFFER(0) Memory { uint memory[]; };
struct Circuit {
    ivec4 place;      /* on the screen: x, y, width, height; width 0: off */
    uvec4 source;     /* first pixel in the buffer, format, field (one.source.w) */
    uvec4 buf;        /* base, width; one.buf.z: samples in a row of a pixel; two.buf.z: samples to move circuit one down in the buffer */
};
UNIFORMS Display {
    Circuit one, two;
    ivec4 origin;     /* of the picture on the screen: x, y; its size */
    uvec4 merge;      /* 1: fixed alpha; the alpha; 1: background instead of circuit two; background colour */
};

GsState g_State;      /* unused, for gs_pixel.h */
GsPrim g_Prim;
#define FN
#define S g_State
#define P g_Prim
#define MEMORY(i) memory[i]
#define TEXEL(i) memory[i]
#define PALETTE(i) 0u
#include "../gs_pixel.h"

/* x and y count samples */
bool fetch(Circuit c, int x, int y, int down, out uint color)
{
    int scale = int(one.buf.z);
    uint a, copy;

    color = 0u;
    x -= c.place.x * scale;
    y -= c.place.y * scale;
    if (x < 0 || y < 0 || x >= c.place.z * scale || y >= c.place.w * scale) {
        return false;
    }
    y = max(y + int(c.source.y) * scale + down, 0);
    copy = uint(y % scale * scale + x % scale) * 0x100000u;
    x /= scale;
    y /= scale;
    a = gsAddress(c.source.z, c.buf.x, c.buf.y, (c.source.x + uint(x)) & 2047u, uint(y) & 2047u);
    color = memory[copy + (a >> 3)];
    if ((c.source.z & 7u) == 2u) {
        color = gsExpand16((color >> ((a & 7u) * 4u)) & 0xFFFFu);
    } else if ((c.source.z & 1u) != 0u) {
        color |= 0x80000000u;
    }
    return true;
}

uvec3 composite(ivec2 at)
{
    int x = at.x + origin.x * int(one.buf.z), y = at.y + origin.y * int(one.buf.z);
    uint a, b;
    bool in1 = fetch(one, x, y, int(two.buf.z), a);
    uvec3 c;

    if (merge.z != 0u || !fetch(two, x, y, 0, b)) {
        b = merge.w;
    }
    c = uvec3(b, b >> 8, b >> 16) & 255u;
    if (in1) {
        uint alpha = merge.x != 0u ? merge.y : min((a >> 24) * 2u, 255u);

        c = ((uvec3(a, a >> 8, a >> 16) & 255u) * alpha + c * (255u - alpha)) / 255u;
    }
    return c;
}

vec4 displayPixel(ivec2 at)
{
    uint field = one.source.w;
    int scale = int(one.buf.z), row = at.y / scale;
    uvec3 c;

    if (field != 0u && origin.w > 1 && (uint(row) & 1u) == (field & 1u)) {
        ivec2 above = at + ivec2(0, row == 0 ? scale : -scale);
        ivec2 below = at + ivec2(0, row + 1 == origin.w ? -scale : scale);

        c = (composite(above) + composite(below) + 1u) / 2u;
    } else {
        c = composite(at);
    }
    return vec4(vec3(c) / 255.0, 1.0);
}
