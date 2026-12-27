#ifndef GS_STATE_H
#define GS_STATE_H

/* The structures between the front end and the renderer modules. C and GLSL at once, see port/graphics/gs_pixel.h. */
#ifndef GLSL
typedef unsigned int uint;
#endif

/* Pixel storage formats */
#define PSMCT32 0u
#define PSMCT24 1u
#define PSMCT16 2u
#define PSMCT16S 10u
#define PSMT8 19u
#define PSMT4 20u
#define PSMT8H 27u
#define PSMT4HL 36u
#define PSMT4HH 44u
#define PSMZ32 48u
#define PSMZ24 49u
#define PSMZ16 50u
#define PSMZ16S 58u

/* GsState.flags */
#define GS_TEXTURE 1u
#define GS_FOG 2u
#define GS_BLEND 4u
#define GS_FIXED_UV 8u        /* UV instead of STQ */
#define GS_TCC 16u
#define GS_AEM 32u
#define GS_DITHER 64u
#define GS_CLAMP_COLOR 128u
#define GS_PABE 256u
#define GS_FBA 512u
#define GS_Z_WRITE 1024u
#define GS_LCM 2048u
#define GS_MAG_LINEAR 4096u
#define GS_FEEDBACK 8192u     /* the texture lies in the frame or depth buffer */
#define GS_INDEXED 16384u
#define GS_AA_LINE 32768u
#define GS_AA_TRIANGLE 65536u
#define GS_NARROW 131072u     /* not of the GS: a window made narrower for a wide screen, takes two samples per pixel */

/* Everything that stays the same between primitives, taken apart. All members have 32 bits: the layout is the same for std430. */
#ifdef GLSL
#define GS_STRUCT(name) struct name
#define GS_STRUCT_END(name)
#else
#define GS_STRUCT(name) typedef struct name
#define GS_STRUCT_END(name) name
#endif

GS_STRUCT(GsState) {
    uint flags;
    uint fbp, fbw, fpsm, fbmsk;               /* base in blocks of 256 bytes, width in 64 pixels, mask in the format of the buffer */
    uint zbp, zpsm;
    uint test;                                /* register TEST */
    uint alpha, fix;                          /* register ALPHA, low and high word */
    uint tpsm, tfx, tw, th;                   /* tw, th: logarithms */
    uint tbp0, tbp1, tbp2, tbp3, tbp4, tbp5, tbp6;
    uint tbw0, tbw1, tbw2, tbw3, tbw4, tbw5, tbw6;
    uint mxl, mmin, lodL;
    int lodK;
    uint wms, wmt, minu, maxu, minv, maxv;
    uint ta0, ta1;
    uint fogcol;
    uint dimx0, dimx1;
    uint image;                /* one plus the word offset of a linear image, or zero */
    uint atlas;                /* one plus the offset of a table of levels and tiles */
    uint hdImage;              /* one plus the word offset of an HD RGBA8888 replacement, or zero */
    uint hdWidth, hdHeight;    /* dimensions of the HD RGBA8888 replacement */
} GS_STRUCT_END(GsState);

/* A primitive after setup. Attributes are planes through (x0, y0). With a higher internal resolution, x and y count samples:
 * `scale` of them in a row and in a column of each pixel. */
GS_STRUCT(GsPrim) {
    int x0, y0, x1, y1;                       /* pixels, x1 and y1 excluded; inside the scissor */
    int tx0, ty0, tx1, ty1;                   /* the texture is sampled between these, included: not beyond the edge of a sprite */
    int e0, e0x, e0y, e1, e1x, e1y, e2, e2x, e2y;   /* a pixel belongs to the primitive if all three are >= 0 */
    uint zlo, zhi, zxlo, zxhi, zylo, zyhi;    /* 48.16 */
    int r, g, b, a, rx, gx, bx, ax, ry, gy, by, ay;   /* 16.16 */
    int fog, fogx, fogy;
    int u, v, ux, vx, uy, vy;                 /* 16.16 in units of 1/16 texel */
    float s, t, q, sx, tx, qx, sy, ty, qy;    /* s and t times the size of the texture in 1/16 texel */
    uint state, palette;
    int scale, bias;                          /* bias: what the finer grid takes off the level of detail, in 1/16 */
    uint exact;                               /* one texel per pixel, taken at the pixel, from the same sample of what was drawn before */
} GS_STRUCT_END(GsPrim);

/* The current contents of the frame and depth buffer at a pixel, in the format of the buffer */
GS_STRUCT(GsPixel) {
    uint color;
    uint z;
} GS_STRUCT_END(GsPixel);

GS_STRUCT(GsWide) {
    uint lo, hi;
} GS_STRUCT_END(GsWide);

#endif
