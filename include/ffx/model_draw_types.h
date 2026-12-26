#ifndef FFX_MODEL_DRAW_TYPES_H
#define FFX_MODEL_DRAW_TYPES_H

/* The request with which op draws a model (OpMdDrawReq). */

#include "common.h"
#include "ffx/int64.h"

/* The GS TEX0 base pointers start at bit 0 (TBP0) and bit 37 (CBP).
 * The renderer adds these offsets to the two words separately. */
typedef union ModelTextureOffsets {
    u32 packed;
    struct { u16 texture, palette; } base;
} ModelTextureOffsets;

/* Vertex and normal tables to draw instead of the model's own; each pointer that is 0 selects the table of the model
 * (OP_MD_RESOLVE_GEOMETRY).
 * The rows are T6_LtPt, or expanded Vec4 for encounter fragments. */
typedef struct __attribute__((aligned(8))) ModelGeometry {
    EE_PTR(void) points;
    EE_PTR(void) normals;
} ModelGeometry;

/* Selects the tables of the model: both pointers are 0. The original clears the pair with one 64-bit store, which is as wide as
 * the two pointers on the EE only. */
#define MODEL_GEOMETRY_CLEAR(geometry) \
    (EE_ONLY(*(u64 *)(geometry) = 0) HOST_ONLY(__builtin_memset((geometry), 0, sizeof(ModelGeometry))))

/* Model draw parameters shared by particle callbacks and the OP renderer. */
typedef struct OpMdDrawReq {
    s32 flags;
    EE_PTR(u8) workBuffer;
    u16 drawId;
    u8 x0A;
    u8 pad0B;
    ModelTextureOffsets textureOffsets;
    union {
        u64 packed;
        struct { s32 u, v; } offset; /* 16.16 texture coordinates */
    } uv;
    union {
        u32 packed;
        u8 channel[4];
    } color;
    u32 specular;
    EE_PTR(void) matrix;
    EE_PTR(struct Vec4) lightColors;
    EE_PTR(struct Vec4) lightPositions;
    EE_PTR(void) localMatrix;
    EE_PTR(void) viewMatrix;
    EE_PTR(u8) packet;
    ModelGeometry geometry;
    u32 x40;
    EE_PTR(void) secondMatrix;
    u32 x48;
    u8 baseLevel;
    u8 lightLevel;
    u8 pad4E[2];
    s16 left, right, top, bottom;
    u8 pad58[0x10];
} OpMdDrawReq;

/* The request filled up to whole quadwords, for users that keep it on the stack or in a record. */
typedef struct OpMdDrawBlock {
    OpMdDrawReq request;
    u8 pad68[8];
} OpMdDrawBlock;

#endif
