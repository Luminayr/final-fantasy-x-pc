#ifndef FFX_09044_OPUS_DRAW_PACKET_H
#define FFX_09044_OPUS_DRAW_PACKET_H

#include "common.h"

/* The orbit and subdivided mesh packets both start with DMA, GIF and ALPHA_1.
 * The orbit packet then adds two more A+D writes. */
typedef struct OpusDrawSetup {
    unsigned long long dma_lo, dma_hi;
    unsigned long long gif_lo, gif_hi;
    u32 alpha_lo, alpha_hi;
    unsigned long long alpha_reg;
} OpusDrawSetup;

/* PACKED GIF vertices. A point has RGBAQ and XYZ2, a textured vertex also has ST. */
typedef struct OpusDrawPoint {
    int r, g, b, a;
    int x, y, z, f;
} OpusDrawPoint;

typedef struct OpusDrawVertex {
    float s, t, q;
    int pad0C;
    OpusDrawPoint point;
} OpusDrawVertex;

typedef struct OpusOrbitSetup {
    OpusDrawSetup base;
    u_long128 zbuf;
    unsigned long long test;
    unsigned long long testRegister;
} OpusOrbitSetup;

typedef struct OpusDrawTags {
    union {
        u_long128 q;
        struct {
            unsigned long long lo;
            unsigned long long hi;
        } u64;
    } tag0;
    u_long128 tag1;
    u_long128 tag2;
} OpusDrawTags;

/* Both producers allocate 0x1300 bytes of scratchpad. The two 0x800-byte
 * banks alternate between packet construction and GIF DMA. Only the
 * subdivided mesh path uses the vectors following the tag templates. */
typedef struct OpusDrawScratch {
    union {
        OpusDrawSetup setup;
        OpusOrbitSetup orbit;
        u8 bank[2][0x800];
        u8 data[0x1020];
    } pkt;
    u32 u1020;
    u32 total_verts;
    u32 u1028;
    u32 u102C;
    u32 buf_idx;
    u32 u1034;
    u32 u1038;
    u32 u103C;
    uptr pkt_start;             /* addresses in the bank, handed to the DMA controller */
    uptr pkt_cur;
    uptr last_giftag;
    u8 pad104C[0xB4];
    OpusDrawTags tags;
    u8 pad1130[0xD0];
    float fadeEnd;              /* 0x1200: distance where the mesh is gone */
    float fadeStart;
    float fadeScale;            /* alpha per unit between the two */
    u32 pad120C;
    u_long128 fadeCenter;
    u8 pad1220[0x60];
    float d0[4];
    float d1[4];
    float d2[4];
    u8 pad12B0[0x50];
} OpusDrawScratch;


#endif
