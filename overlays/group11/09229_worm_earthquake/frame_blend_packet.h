#ifndef FFX_FRAME_BLEND_PACKET_H
#define FFX_FRAME_BLEND_PACKET_H

#include "common.h"

/* Full-screen triangle strip textured with a frame buffer, 16 quadwords. */
typedef struct {
    unsigned long long link[2];      /* 0x00: DMA tag, filled when the packet is queued */
    unsigned long long gifTag;       /* 0x10 */
    unsigned long long gifRegs;      /* 0x18 */
    unsigned long long texa;         /* 0x20: value and register number of each A+D pair */
    unsigned long long texaReg;      /* 0x28 */
    unsigned long long alpha;        /* 0x30 */
    unsigned long long alphaReg;     /* 0x38 */
    unsigned long long xyOffset;     /* 0x40 */
    unsigned long long xyOffsetReg;  /* 0x48 */
    unsigned long long clamp;        /* 0x50 */
    unsigned long long clampReg;     /* 0x58 */
    unsigned long long tex0;         /* 0x60 */
    unsigned long long tex0High;     /* 0x68 */
    u32 rgba[4];                /* 0x70 */
    float stq0[4];              /* 0x80 */
    u32 xyz0[4];                /* 0x90 */
    float stq1[4];              /* 0xA0 */
    u32 xyz1[4];                /* 0xB0 */
    float stq2[4];              /* 0xC0 */
    u32 xyz2[4];                /* 0xD0 */
    float stq3[4];              /* 0xE0 */
    u32 xyz3[4];                /* 0xF0 */
} FrameBlendPacket;


#endif
