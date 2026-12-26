#ifndef FFX_OP_MD_SCRATCH_H
#define FFX_OP_MD_SCRATCH_H

#include "ffx/types.h"
#include "ffx/model_draw_types.h"
#include "ffx/types_task.h"

#define MODEL_REQUEST_PREFIX __builtin_offsetof(OpMdDrawReq, left)

/* OpMdDrawReq.flags */
enum {
    MODEL_REQ_PATH3 = 0x4,           /* send the packets directly over PATH3, without an ordering table */
    MODEL_REQ_MODEL_ZBUF = 0x8,      /* take ZBUF from g_OpMdGsEnvPacket, not from g_GsEnvInitPacket */
    MODEL_REQ_CULL_BACK = 0x10,      /* drop the faces that show their back */
    MODEL_REQ_UNLIT = 0x20,          /* leave out the lighting of the normals */
    MODEL_REQ_POINT_LIGHTS = 0x40,   /* light every vertex with four point lights */
    MODEL_REQ_ORDERED = 0x80,        /* link every packet into the ordering table at its own depth */
    MODEL_REQ_FOG_SCALE = 0x100,     /* fog: the first of two curves for the colour scale */
    MODEL_REQ_FOG_VALUE = 0x200,     /* fog: the first of two curves for the fog value */
    MODEL_REQ_FOG = MODEL_REQ_FOG_SCALE | MODEL_REQ_FOG_VALUE,
    MODEL_REQ_FLOAT_VERTICES = 0x400, /* the vertices are floats, not s16; also a flag of the model */
    MODEL_REQ_CLIP = 0x2000          /* clip the primitives at the borders of the view */
};

typedef struct {
    u64 control, registers;
} ModelGifTag;

typedef union {
    float values[16];
    u_long128 row[4];
} ModelScratchMatrix;

/* Shared with the OP_MD_DRAW VU blocks. The counters occupy a single
 * quadword cleared before dispatch. The following GIF tag is read with lq. */
typedef struct ModelRenderScratch {
    u8 reserved[0x180];
    EE_PTR(u8) orderingTable;
    u8 pad184[0x60 - sizeof(EePtr)];
    s32 triangles, quads;
    u8 pad1E8[8];
    ModelGifTag primitiveTag; /* of the current group; the drawers copy it in front of the vertices */
    ModelScratchMatrix clipMatrix;
    ModelScratchMatrix modelMatrix;
    ModelGifTag clipTag;
    EE_PTR(ModelGifTag) activeTag;
    u8 pad294[0x30 - sizeof(EePtr)];
    u16 packetBytes, packetQwords;
    u8 pad2C4[0x0C];
    /* The one8 path clears the three pointers together with sq. */
    EE_PTR(u8) dmaStart;
    EE_PTR(u8) primitiveStart;
    EE_PTR(u8) bucket;
    u8 pad2DC[4];
    ModelGifTag adTag;
    u8 pad2F0[0x10];
    /* Only the first five quadwords of the request are copied. The VU
     * loops reuse the tail for normalized color, UV scroll and specular. */
    union {
        OpMdDrawReq request;
        struct {
            u8 requestPrefix[MODEL_REQUEST_PREFIX];
            Vec4 color;
            s32 uvScroll[4];
            Vec4 specular;
        } shading;
    } state;
    u8 pad380[0x10];
    EE_PTR(u8) normals; /* the clipping path uses this slot for screen coordinates */
    EE_PTR(u8) vertices;
    EE_PTR(u8) clip;
    EE_PTR(u8) fog;
    u8 pad3A0[0x30];
    /* VU0 draw loops borrow the full 128-bit EE registers in reverse slot order. */
    u_long128 savedS2, savedS1, savedS0;
} ModelRenderScratch;

/* The draw macros use consecutive quadword displacements from each base. */
typedef char ModelRenderSlotCheck[
    (offsetof(ModelRenderScratch, state.shading.uvScroll) == offsetof(ModelRenderScratch, state.shading.color) + 16 &&
     offsetof(ModelRenderScratch, state.shading.specular) == offsetof(ModelRenderScratch, state.shading.color) + 32 &&
     offsetof(ModelRenderScratch, savedS1) == offsetof(ModelRenderScratch, savedS2) + 16 &&
     offsetof(ModelRenderScratch, savedS0) == offsetof(ModelRenderScratch, savedS2) + 32) ? 1 : -1];

#define MODEL_RENDER(spr) ((ModelRenderScratch *)(spr))

#define MODEL_BUCKETS 0x1000 /* of g_OpModelOrderingTable */
#define MD_BUCKET_DEPTH 0x3000 /* depth of one bucket of the ordering table, 28.4 */

/* From here on the scratchpad area belongs to the renderer, behind the ModelRenderScratch */
#define MODEL_SCRATCH_OWN 0x400

#define MODEL_COLOR_NEUTRAL 0x80808080 /* colour of a request or vertex that leaves a texture as it is */

/* The draw request overrides both ALPHA bytes together. */
#define MODEL_ALPHA(req) (((const u8 *)&(req)->drawId)[0])
#define MODEL_ALPHA_FIX(req) (((const u8 *)&(req)->drawId)[1])

/* The model renderers build their DMA chain at scratchpad offset 0x100.
 * Four-register draws omit TEST. The groups OMD_EXTENDED_GT3 put their own
 * value into CLAMP and add a second TEX0, which replaces the first. */
typedef struct {
    u8 reserved[0x100];
    u64 dma[2];
    u64 gif[2];
    struct {
        u32 words[2];
        u64 reg;
    } tex0;
    struct {
        u32 alpha, fix;
        u64 reg;
    } blend;
} ModelDrawScratch;

/* Separate packed and split TEX0 views keep the word loads independent
 * of the doubleword writes in the environment mapping pass. */
typedef struct {
    u8 reserved[0x120];
    GsAdPacket tex0;
} ModelPackedTex;

typedef struct {
    ModelDrawScratch head;
    u_long128 test, zbuf;
    GsAdPacket clamp;
} ModelFullDraw;

typedef struct {
    ModelDrawScratch head;
    u_long128 zbuf;
    GsAdPacket clamp;
} ModelCompactDraw;

typedef struct {
    ModelDrawScratch head;
    u8 reserved[0x10];
    GsAdPacket clamp, tex0; /* clamp as in ModelCompactDraw */
} ModelExtraDraw;

#define MODEL_DRAW(spr) ((ModelDrawScratch *)(spr))
#define MODEL_FULL(spr) ((ModelFullDraw *)(spr))
#define MODEL_COMPACT(spr) ((ModelCompactDraw *)(spr))
#define MODEL_EXTRA(spr) ((ModelExtraDraw *)(spr))

/* Extended flat triangles omit the three vertex color words. */
typedef struct {
    u16 v[3], pad;
    u32 uv[3];
    u16 n[3], pad1A;
} OmdFlatTriangle;

typedef struct {
    OmdG3 face;
    u8 reserved14[12];
} OmdTriangle20;

#endif
