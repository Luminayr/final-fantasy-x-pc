/* tu_331 0x2b6b50-0x2cec08: medium; ~op (config/tu_map.tsv) */
/* DEBT(NAME): module and names guessed: misc wrappers (see w10.h). */
#include "common.h"
#include "ffx/disc_ptr.h"
#include "ffx/dma_channel.h"
#include "ffx/gs_env.h"
#include "ffx/model_draw.h"
#include "ffx/oef2.h"
#include "vu0.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/platform_cd.h"
#include "op_vu0.h"
#include "op_md_scratch.h"

extern s32 D_004F4140[];

/* Resolve the two optional table overrides independently. The point
 * pointer is read before the packet cursor is aligned. */
#define OP_MD_RESOLVE_GEOMETRY(req, model, pointsArg) { \
    void *vp; \
    void *np; \
    if ((pointsArg) == 0) { \
        s32 offset = (model)->va; \
        vp = (u8 *)(model) + offset; \
    } else { \
        vp = (pointsArg); \
    } \
    np = EE_GET(void *, (req)->geometry.tables.normals); \
    if (np == 0) { \
        np = (u8 *)(model) + (model)->na; \
    } \
    (req)->geometry.tables.points = EE_PUT(vp); \
    (req)->geometry.tables.normals = EE_PUT(np); \
}

s32 op_md_size_get(void *model)
{
    OmdH *hdr = model;
    OmdPrimH *group = hdr->prim;

    while (1) {
        s32 size;
        s32 type;
        s32 count;
        s32 bytes;

        switch (group->ptype & 0xF0) {
        case 0x10:
        case 0x20:
            return 0;
        case 0xF0:
            group++;
            size = (u8 *)group - (u8 *)hdr;
            size += hdr->vc * 6;
            size += hdr->nc * 6;
            return (size + 0xF) & 0x7FFFFFF0;
        }
        type = (u8)group->ptype & 7;
        count = group->pc;
        type = D_004F4140[type];
        bytes = type * count;
        group = (OmdPrimH *)(bytes + (u8 *)group);
        group++;
    }
}

extern char g_OpMdCopyZeroSizeErrMsg[];
extern void func_002EA328(s32 status) __attribute__((noreturn));

void op_md_copy(u_long128 *src, u_long128 *dst)
{
    s32 n = op_md_size_get(src);
    u_long128 *s;
    u_long128 *d;

    if (n == 0)
    {
        DebugPrintf(g_OpMdCopyZeroSizeErrMsg);
        func_002EA328(1);
    }
    s = src;
    d = dst;
    n /= 16;
    while (n > 0)
    {
        *d++ = *s++;
        n--;
    }
}

/* DEBT(FAKE): tex0 split via a real-instruction asm. Every C form of the TBP/CBP
 * extraction either truncates the u64 (dsll32/dsra32 or andi 0xffff) before the
 * s16 subtraction or ties tbp to a1; the target does andi/dsrl32/andi straight on a1. */
void op_md_tex0_change_limit(OmdH *a, u64 tex0, s32 c, s32 e)
{
    u16 lo = c;
    u16 hi = e;
    OmdPrimH *p;
    OmdPrimH *start;
    int tbp;
    int cbp;
    s16 d;
    s16 tmin;
    s16 cmin;
    u8 flag;
    u8 flag2;
    s32 k;
    s32 n;

    OP_TEX0_BASES(tbp, cbp, tex0);
    p = a->prim;
    start = p;
    cmin = 0x3FFF;
    tmin = 0x3FFF;
    while (1) {
        flag = (u8)p->ptype;
        switch (p->ptype) {
        case -1:
            goto done1; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        if (flag & 2) {
            d = p->tex0.halves[0] & 0x3FFF;
            d -= tbp;
            if (d < tmin) {
                tmin = d;
            }
            d = (p->tex0.words[1] >> 5) & 0x3FFF;
            d -= cbp;
            if (d < cmin) {
                cmin = d;
            }
        }
        k = D_004F4140[flag & 7];
        n = p->pc;
        p = (OmdPrimH *)(k * n + (u8 *)p);
        p++;
    }

done1:
    p = start;
    while (1) {
        flag2 = (u8)p->ptype;
        switch (p->ptype) {
        case -1:
            return;
        }
        if (flag2 & 2) {
            d = p->tex0.halves[0] & 0x3FFF;
            if (d >= lo && d <= hi) {
                d = d - tmin;
                if (d < 0) {
                    d = 0;
                }
                p->tex0.words[0] = (p->tex0.words[0] & 0xFFFFC000) | d;
                d = (p->tex0.words[1] >> 5) & 0x3FFF;
                d = d - cmin;
                if (d < 0) {
                    d = 0;
                }
                p->tex0.words[1] = (p->tex0.words[1] & 0xFFF8001F) | (d << 5);
            }
        }
        k = D_004F4140[flag2 & 7];
        n = p->pc;
        p = (OmdPrimH *)(k * n + (u8 *)p);
        p++;
    }
}

void op_md_tex0_change(OmdH *a, u64 b) {
    op_md_tex0_change_limit(a, b, 0, 0x4000);
}

/* DEBT(FAKE): preserve both u16 extensions before masking the two TEX0 addresses. */
void op_md_tex0_change_tbp_cbp(OmdH *a0, u16 a1, u16 a2) {
    u32 _a1 = a1;
    u32 _a2 = a2;
    u64 t0;
    u64 t1;
    u64 res;
    t0 = _a1 & 0x3FFF;
    t1 = _a2 & 0x3FFF;
    res = t0 | (t1 << 37);
    op_md_tex0_change(a0, res);
}

/* DEBT(FAKE): preserve both u16 extensions before masking the two TEX0 addresses. */
void op_md_tex0_change_limit_tbp_cbp(OmdH *a0, u16 a1, u16 a2, u16 a3, u16 a4) {
    u32 _a1 = a1;
    u32 _a2 = a2;
    u64 t0;
    u64 t1;
    u64 res;
    t0 = _a1 & 0x3FFF;
    t1 = _a2 & 0x3FFF;
    res = t0 | (t1 << 37);
    op_md_tex0_change_limit(a0, res, a3, a4);
}

void op_md_tex0_reset(void *p, u64 v)
{
    OmdPrimH *q = ((OmdH *)p)->prim;

    while (1) {
        u8 flags;
        u32 hi;
        if (q->ptype == -1) {
            return;
        }
        flags = (u8)q->ptype;
        /* DEBT(FAKE): reproduce the in-loop split and stores. EE GCC hoists both halves in C. */
        OP_STORE_TEX0(q, v, hi);
        q = (OmdPrimH *)(D_004F4140[flags & 7] * q->pc + (u8 *)q) + 1;
    }
}

void op_md_tex0_remap(void *arg0, u16 arg1, u16 arg2, u16 arg3, u16 arg4)
{
    u32 word;
    u32 type;
    OmdPrimH *group;
    u32 s2 = arg2 << 5;
    u32 s4 = arg4 << 5;

    group = ((OmdH *)arg0)->prim;
    while (1) {
        if (group->ptype == -1) {
            return;
        }
        type = (u8)group->ptype & 7;
        if (type & 2) {
            word = group->tex0.words[0];
            if ((word & 0x3FFF) == arg1) {
                group->tex0.words[0] = (word & 0xFFFFC000) | arg3;
            }
            word = group->tex0.words[1];
            if ((word & 0x7FFE0) == s2) {
                group->tex0.words[1] = (word & 0xFFF8001F) | s4;
            }
        }
        group = (OmdPrimH *)((u8 *)group + D_004F4140[type] * group->pc) + 1;
    }
}

s32 op_md_packet_size_check(OmdH *model, u8 *packet, int count) {
    return 0;
}

void op_md_vn_index_sub(MdcTriangle *triangle, MdcVertexNormals *work);

sptr op_md_vn_index(OmdH *model, MdcNormalIndex *out, MdcVertexNormals *work)
{
    int i;
    MdcTriangleGroup *group;
    MdcTriangle *triangle;
    u16 *dst;
    u16 *src;
    s16 n;

    model->vna = (u8 *)out - (u8 *)model;
    model->flag |= 8;
    src = (u16 *)work;
    for (i = 0; i < model->vc; i++, src += sizeof(*work) / sizeof(*src)) {
        *src = 0;
    }
    group = mdcTriangleGroups(model);
    while (group->type != -1) {
        triangle = group->triangles;
        for (i = 0; i < group->count; i++, triangle++) {
            op_md_vn_index_sub(triangle, work);
        }
        group = (MdcTriangleGroup *)triangle;
    }
    dst = &out->normalCount;
    *dst = model->nc;
    dst = out->lists;
    for (i = 0; i < model->vc; i++) {
        src = (u16 *)(i * (int)sizeof(*work) + (uptr)work);
        n = *src++;
        *dst++ = n;
        for (; n > 0; n--) {
            *dst++ = *src++;
        }
    }
    return ((sptr)dst + 0xF) & (EE_ADDRESS_MASK & ~(uptr)0xF);
}

void op_md_vn_index_sub(MdcTriangle *triangle, MdcVertexNormals *work)
{
    MdcVertexNormals *list;
    s16 n;
    s16 *p;
    int i;

    /* Keep the first occurrence of each normal for this vertex. Unrolling
     * the three corners keeps their vertex and normal offsets constant. */
#define ADD_NORMAL(corner) \
    i = 0; \
    list = &work[(u16)triangle->vertex[corner]]; \
    n = list->count; \
    p = list->indices; \
    for (; i < n; i++, p++) { \
        if (*p == triangle->normal[corner]) goto next##corner; /* goto: normal already listed: skip the append */ \
    } \
    *p = triangle->normal[corner]; \
    list->count = n + 1; \
next##corner:
    ADD_NORMAL(0);
    ADD_NORMAL(1);
    ADD_NORMAL(2);
#undef ADD_NORMAL
}

void op_ffxlight_to_omdlight(u8 *a0, u8 *a1, u32 *a2)
{
    float col[4] __attribute__((aligned(16)));
    u32 one;
    u32 res;

    Sg_LightGetDir(0, a1);
    Sg_LightGetDir(1, a1 + 0x10);
    Sg_LightGetDir(2, a1 + 0x20);
    MMI_SQ_ZERO(0x30, a1);
    one = 0x3F800000;
    op_light_flip_directions(a1);
    *(u32 *)(a1 + 0x0C) = one;
    *(u32 *)(a1 + 0x1C) = one;
    *(u32 *)(a1 + 0x2C) = one;
    Sg_LightGetColor(0, a0);
    Sg_LightGetColor(1, a0 + 0x10);
    Sg_LightGetColor(2, a0 + 0x20);
    MMI_SQ_ZERO(0x30, a0);
    EE_PROTO(int (*)(int, void *), Sg_LightGetColor)(3, col);
    OP_LIGHT_COLOR_RGBA(res, col);
    *a2 = res;
}

/* ambient light colour packed to RGBA8 */
u32 op_ffxambient_to_omdambient(void)
{
    float col[4] __attribute__((aligned(16)));
    u32 res;

    EE_PROTO(int (*)(int, void *), Sg_LightGetColor)(3, col);
    OP_LIGHT_COLOR_RGB(res, col);
    return res;
}

void *op_oef2_entry_link(W10PackedResource *resource, int index)
{
    uptr entryAddress;
    u32 value;

    entryAddress = resource->entries;
    if (entryAddress > 0xFFFFF)
    {
        entryAddress += index * sizeof(W10PackedResourceEntry);
        /* DEBT(CAST): packed resources store target addresses as 32-bit words. */
        value = DISC_PTR(W10PackedResourceEntry, entryAddress)->value;
        if (value == DISC_ADDR(resource))
        {
            value = 0;
        }
        return DISC_PTR(void, value);
    }

    entryAddress += index * sizeof(W10PackedResourceEntry);
    /* DEBT(CAST): unresolved table and target words are relative to this resource. */
    entryAddress += (uptr)resource;
    value = ((W10PackedResourceEntry *)entryAddress)->value;
    if (value == 0)
    {
        return 0;
    }
    return (void *)((s32)value + (sptr)resource);
}

/* Prepares the scratchpad block at spr for one model: copies the request, resolves the vertex and normal tables, splits
 * the work buffer, and writes the constant part of the register packet at 0x100. Returns the copy of the request. */
OpMdDrawReq *op_md_spr_init(OmdH *omd, OpMdDrawReq *req, void *spr)
{
    ModelRenderScratch *scratch = MODEL_RENDER(spr);
    ModelCompactDraw *draw = MODEL_COMPACT(spr);
    OpMdDrawReq *copy = &scratch->state.request;
    u8 *work;

    __builtin_memcpy(copy, req, MODEL_REQUEST_PREFIX);
    vu0m_zero(&scratch->triangles, 16);
    if (copy->geometry.tables.points == 0) {
        copy->geometry.tables.points = EE_PUT((void *)((u8 *)omd + omd->va));
    }
    if (copy->geometry.tables.normals == 0) {
        copy->geometry.tables.normals = EE_PUT((u8 *)omd + omd->na);
    }
    work = EE_GET(void *, copy->workBuffer);
    scratch->vertices = EE_PUT(work);
    scratch->normals = EE_PUT(work + omd->vc * 16);
    scratch->fog = EE_PUT(EE_GET(u8 *, scratch->normals) + omd->nc * 16);

    draw->head.dma[0] = 0x70000005; /* end tag, 5 quadwords */
    draw->head.dma[1] = 0;
    draw->head.gif[0] = 0x4000000000008001ULL; /* 4 A+D registers */
    draw->head.gif[1] = 0xEEEEEEEEULL;
    draw->head.tex0.reg = 0x06; /* TEX0_1 */
    if (copy->drawId != 0) {
        draw->head.blend.alpha = MODEL_ALPHA(copy);
        draw->head.blend.fix = MODEL_ALPHA_FIX(copy);
    } else {
        draw->head.blend.alpha = omd->blend.bytes.alpha;
        draw->head.blend.fix = omd->blend.bytes.alphafix;
    }
    draw->head.blend.reg = 0x42; /* ALPHA_1 */
    draw->zbuf = copy->flags & 8 ? g_OpMdGsEnvPacket.zbuf.quad : g_GsEnvInitPacket.zbuf.quad;
    if (omd->flag & 0x10) { /* clamp to the region of the request */
        draw->clamp.data = 0xA | (u64)(u16)req->left << 4 | (u64)(u16)req->right << 14 | (u64)(u16)req->top << 24
                           | (u64)(u16)req->bottom << 34;
    } else {
        draw->clamp.data = omd->flag & 4 ? 0 : 5; /* repeat, or clamp both directions */
    }
    draw->clamp.reg = 0x08; /* CLAMP_1 */
    return copy;
}

extern float g_OpMdEtcLightAngle0;
extern float g_OpMdEtcLightVec0[4];
extern float g_OpMdEtcLightAngle1;
extern float g_OpMdEtcLightVec1[4];
extern float g_OpMdEtcLightAngle2;
extern float g_OpMdEtcLightVec2[4];
extern float g_OpMdEtcLightAngle3;
extern float g_OpMdEtcLightVec3[4];
extern float g_OpMdEtcLightPositions[16];
extern u8 g_OpMdEtcPacket[];
extern u_long128 g_OpMdEtcLightMarkerColors[];
extern u8 g_OpMdEtcLightColors[];

#define B7590_RAD(a) ((a) * 3.1415920257568359375f * 0.00048828125f)

typedef struct {
    u64 dma0;
    u64 dma1;
    u64 gif0;
    u64 gif1;
} B7590PktHdr;

void opu_md_etc_draw(void *model, void *matrix, void *local, void *transform, void *packet)
{
    u8 pad[0x80]; /* DEBT(FAKE): unused 0x80 bytes of frame below the request block */
    OpMdDrawBlock block;
    float *m;
    u8 *q;
    u_long128 *src;
    int i;
    float r;
    /* m is deliberately reused for the matrix and then the packet, as the original does (one register, $s2) */
    float *v0 = g_OpMdEtcLightVec0;
    float *v1 = g_OpMdEtcLightVec1;
    float *v3;
    float *v2;

    v2 = g_OpMdEtcLightVec2;
    v3 = g_OpMdEtcLightVec3;
    m = g_OpMdEtcLightPositions;

    v0[0] = func_002E8278(B7590_RAD(g_OpMdEtcLightAngle0)) * 40.0;
    v0[1] = 0.0f;
    v0[2] = func_002E7B28(B7590_RAD(g_OpMdEtcLightAngle0)) * 40.0;
    v1[0] = 0.0f;
    v1[1] = func_002E8278(B7590_RAD(g_OpMdEtcLightAngle1)) * 40.0;
    v1[2] = func_002E7B28(B7590_RAD(g_OpMdEtcLightAngle1)) * 40.0;
    v2[0] = func_002E8278(B7590_RAD(g_OpMdEtcLightAngle2)) * 0.0;
    v2[1] = func_002E8278(B7590_RAD(g_OpMdEtcLightAngle2)) * 40.0;
    r = func_002E7B28(B7590_RAD(g_OpMdEtcLightAngle2)) * 40.0;
    v2[2] = r;
    v3[0] = func_002E8278(B7590_RAD(g_OpMdEtcLightAngle3)) * 50.0;
    v3[1] = func_002E7B28(B7590_RAD(g_OpMdEtcLightAngle3)) * 80.0;
    r = func_002E7B28(B7590_RAD(g_OpMdEtcLightAngle3)) * 80.0;
    v3[2] = r;

    m[0] = -v0[0];
    m[1] = -v0[1];
    m[2] = -v0[2];
    m[3] = 1.0f;
    m[4] = -v1[0];
    m[5] = -v1[1];
    m[6] = -v1[2];
    m[7] = 1.0f;
    m[8] = -v2[0];
    m[9] = -v2[1];
    m[10] = -v2[2];
    m[11] = 1.0f;
    m[12] = -v3[0];
    m[13] = -v3[1];
    m[14] = -v3[2];
    m[15] = 1.0f;
    m = (float *)g_OpMdEtcPacket;
    {
        B7590PktHdr *hdr = (B7590PktHdr *)m;
        hdr->gif0 = 0x3003400000008004ULL;
        hdr->gif1 = 0x441;
    }
    q = (u8 *)m + 0x20;
    sceVu0RotTransPers((u8 *)m + 0x30, transform, v0, 0);
    sceVu0RotTransPers((u8 *)m + 0x60, transform, v1, 0);
    sceVu0RotTransPers((u8 *)m + 0x90, transform, v2, 0);
    sceVu0RotTransPers((u8 *)m + 0xC0, transform, v3, 0);
    src = g_OpMdEtcLightMarkerColors;
    for (i = 3; i >= 0; i--) {
        *(u_long128 *)(q + 0x20) = *(u_long128 *)(q + 0x10);
        *(s32 *)(q + 0x10) -= 0x100;
        *(s32 *)(q + 0x14) -= 0x80;
        *(s32 *)(q + 0x20) += 0x100;
        *(s32 *)(q + 0x24) += 0x80;
        *(u_long128 *)q = *src++;
        q += 0x30;
    }
    op_packet_add_ot_after_ppp((u8 *)m, (q - (u8 *)m) / 16, 0, 0);
    sceVu0InversMatrix((u_long128 *)local, (const u_long128 *)local);
    block.request.flags = 0x41C;
    block.request.workBuffer = EE_PUT(packet);
    block.request.drawId = 0x88;
    block.request.textureOffsets.packed = 0;
    block.request.color.packed = 0x80808080;
    block.request.specular = 0x40404040;
    block.request.secondMatrix = EE_PUT(matrix);
    block.request.matrix = EE_PUT(matrix);
    block.request.lightColors = EE_PUT((Vec4 *)g_OpMdEtcLightColors);
    block.request.lightPositions = EE_PUT((Vec4 *)g_OpMdEtcLightPositions);
    block.request.localMatrix = EE_PUT(local);
    block.request.packet = EE_PUT((u8 *)EE_ADDR(0x6C00000));
    block.request.geometry.packed = 0;
    block.request.x40 = 0;
    op_md_chara_path3(model, &block.request);
}

void op_md_draw_map_test(OmdH *model, void *matrix, void *packet)
{
    OpMdDrawReq req;

    req.matrix = EE_PUT(matrix);
    req.workBuffer = EE_PUT(packet);
    req.drawId = 0x88;
    req.color.packed = 0x80808080;
    req.flags = 0x41C;
    req.textureOffsets.packed = 0;
    req.uv.packed = 0;
    req.specular = 0;
    req.secondMatrix = 0;
    req.packet = 0;
    req.geometry.packed = 0;
    req.x40 = 0;
    op_md_path3(model, &req);
}

extern s32 g_Op1MdDrawSavedRa;
extern u8 g_OpCameraMatrix[];
extern u8 g_OpScreenMatrix[];
void op_mul_m(void *a, void *b, void *c);
u8 *op_md_path3_clip(OmdH *a, OpMdDrawReq *req);
u8 *op_md_path3_fog(OmdH *a, OpMdDrawReq *req);
u8 *op_md_prim_ot_fog(OmdH *a, OpMdDrawReq *req);
u8 *op_md_prim_ot(OmdH *a, OpMdDrawReq *req);
u8 *op_md_one8_fog(OmdH *a, OpMdDrawReq *req);
u8 *op_md_one8(OmdH *a, OpMdDrawReq *req);

u8 *op1_md_draw(OmdH *a, OpMdDrawReq *req)
{
    u32 flags;

    MIPS_STORE_RA(&g_Op1MdDrawSavedRa);
    flags = (u32)req->flags;
    if (flags & 0x2000) {
        return op_md_path3_clip(a, req);
    } else if (flags & 4) {
        if (flags & 0x300) {
            return op_md_path3_fog(a, req);
        } else {
            return op_md_path3(a, req);
        }
    } else if (flags & 0x80) {
        if (flags & 0x300) {
            return op_md_prim_ot_fog(a, req);
        } else {
            return op_md_prim_ot(a, req);
        }
    } else {
        if (flags & 0x300) {
            return op_md_one8_fog(a, req);
        } else {
            return op_md_one8(a, req);
        }
    }
}

u8 *op1_mdc_draw(MdcHdr *mdc, OpMdDrawReq *req, void *m2, void *m3, void *m4)
{
    u8 m0[0x40];
    u8 m40[0x40];
    u8 m80[0x40];
    u8 pad[0x80]; /* DEBT(PADDING): unused stack space */
    void *saved_20;
    void *saved_2C HOST_ONLY(= EE_GET(void *, req->localMatrix)); /* never set in the original: a wrong pointer is restored */
    MdcModelEntry *e;
    int i;
    u8 *ret;

    saved_20 = EE_GET(void *, req->matrix);
    req->matrix = EE_PUT(m40);
    req->localMatrix = EE_PUT(m80);
    if (m3 == 0) {
        m3 = g_OpCameraMatrix;
    }
    if (m4 == 0) {
        m4 = g_OpScreenMatrix;
    }
    op_mul_m(m0, m4, m3);
    e = mdc->entries;
    i = mdc->count;
    ret = EE_GET(u8 *, req->packet);
    for (; i > 0; i--, e++) {
        op_mul_m(m80, m2, EE_GET(void *, e->mat));
        op_mul_m(m40, m0, m80);
        op_md_chara_path3(mdcModel(e), req);
    }
    req->matrix = EE_PUT(saved_20);
    req->localMatrix = EE_PUT(saved_2C);
    return ret;
}

sptr op1_mdc_ref_nolight(MdcHdr *mdc, OpMdDrawReq *req, void *m2, void *m3, void *m4, const Oef2Texture *envTex, float f, void *m6)
{
    u8 m0[0x40];
    u8 m40[0x40];
    u8 m80[0x40];
    u8 pad[0x80]; /* DEBT(PADDING): unused stack space */
    void *saved_20;
    void *saved_2C HOST_ONLY(= EE_GET(void *, req->localMatrix)); /* never set in the original: a wrong pointer is restored */
    MdcModelEntry *e;
    int i;

    saved_20 = EE_GET(void *, req->matrix);
    req->matrix = EE_PUT(m40);
    req->localMatrix = EE_PUT(m80);
    if (m3 == 0) {
        m3 = g_OpCameraMatrix;
    }
    if (m4 == 0) {
        m4 = g_OpScreenMatrix;
    }
    op_mul_m(m0, m4, m3);
    e = mdc->entries;
    for (i = mdc->count; i > 0; i--, e++) {
        op_mul_m(m80, m2, EE_GET(void *, e->mat));
        op_mul_m(m40, m0, m80);
        op_mul_m(m80, m6, EE_GET(void *, e->mat));
        op_md_ref_nolight(mdcModel(e), req, envTex, f);
    }
    req->matrix = EE_PUT(saved_20);
    req->localMatrix = EE_PUT(saved_2C);
    return (sptr)EE_GET(u8 *, req->packet);
}

int op_mdc_triangle_count(MdcHdr *mdc)
{
    int n = mdc->count;
    int i = 0;
    MdcModelEntry *e = mdc->entries;
    int total = 0;

    if (n != 0) {
        int count = n;
        int triangleType = MDC_TRIANGLE_GROUP;
        int stride = sizeof(MdcTriangle);

        do {
            MdcTriangleGroup *p = mdcTriangleGroups(mdcModel(e));
            int tag;

            e++;
            tag = p->type;
            if (tag == triangleType) {
                int next_i = i + 1;

                do {
                    int k = p->count;

                    total += k;
                    n = k * stride;
                    p = (MdcTriangleGroup *)((u8 *)p + n);
                    p++;
                } while (p->type == triangleType);
                i = next_i;
            } else {
                tag = i + 1;
                i = tag;
            }
        } while (i < count);
    }
    return total;
}

/* Transforms every vertex of every mesh of model and grows the box [min, max] (xyz) around them. */
void op_md_list_bounds(MdcHdr *model, void *view, float *min, float *max)
{
    float m[4][4];
    int n;
    MdcModelEntry *part;

    min[2] = 16777216.0f;
    min[1] = 16777216.0f;
    min[0] = 16777216.0f;
    max[2] = -16777216.0f;
    max[1] = -16777216.0f;
    max[0] = -16777216.0f;
    VU0_LQC2(16, 0, min);
    VU0_LQC2(17, 0, max);
    n = model->count;
    part = model->entries;
    for (; n > 0; n--, part++) {
        OmdH *mesh = (OmdH *)EE_GET(u8 *, part->pkt);
        Vec4 *v = (Vec4 *)(mesh->va + (sptr)mesh);
        int k = mesh->vc;

        op_mul_m(m, view, EE_GET(void *, part->mat));
        OP_MD_BBOX_TRANSFORM_VERTS(m, v, k);
    }
    VU0_SQC2(16, 0, min);
    VU0_SQC2(17, 0, max);
}

extern u8 g_OpModelOrderingTable[];
extern u8 g_OpFogParam[];
extern u32 g_OpTexSizeTable[];
extern char g_OpMdOne8LightErrMsg[];
extern char g_OpMdOnefLightErrMsg[];
extern char g_OpMdCharaPath3Fmt[];
extern char g_OpMdDrawZbufLightErrMsg[];
extern void op_matrix_light4_vector(void *, void *, void *);
extern void op_md_vertex_point4_s16(void *, void *, void *);
extern void op_md_vertex_point4_float(void *, void *, void *);
extern OpMdDrawReq *op_md_spr_init(OmdH *omd, OpMdDrawReq *req, void *spr);
extern void op_md_ref_uv_make(void *omd, void *req, void *spr, void *envBuf, int param, int w, int h);
void op_md_normal_light4_plus_ffx(void *omd, void *req, void *spr);
void op_md_vertex_point4_plus_ffx_fog(void *omd, void *req, void *spr);
void func_002EA328(int code);


static inline u16 opTextureBase(const u16 *base) { return *base; }
static inline u32 opUvOffset(const s32 *offset) { return *offset; }

/* DEBT(CAST): direct union loads change the scheduling of TEX0 and the DMA tag. */
#define MODEL_TEX0_WORDS(prim) ((const u32 *)((const u8 *)(prim) + offsetof(OmdPrimH, tex0)))

#include "op_md_vu0.h"

/* DEBT(CAST): The quad paths save a raw packet word on the stack.
 * Direct pointer loads change scheduling around the draw counters. */
static inline u32 modelPacketWord(const u8 *scratch)
{
    return *(const u32 *)(scratch + offsetof(ModelRenderScratch, state.request.packet));
}

/* Shared setup helpers for the duplicated OMD model renderer paths. */
#define OP_MD_SETUP_COLOR_SPECULAR(reqBuf, spr2) \
    { \
        u32 col = (reqBuf)->color.packed; \
        OP_MD_UNPACK_COLOR(col); \
    } \
    OP_MD_STORE_COLOR(spr2); \
    { \
        u32 *specPtr = &(reqBuf)->specular; \
        OP_MD_UNPACK_SPECULAR(specPtr, spr2); \
    }

#define OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, texTab, reqBuf) \
    { \
        u32 scrollU = opUvOffset(&(reqBuf)->uv.offset.u); \
        u32 scrollV = opUvOffset(&(reqBuf)->uv.offset.v); \
        OP_MD_ENV_UV_SCROLL_AND_KICK(spr2, texTab, scrollU, scrollV); \
    }

#define OP_MD_ADD_STAT_S8(field, cnt) \
    { \
        OpDrawStats *st = &g_OpDrawStats; \
        s32 c = st->field; \
        st->field = c + (cnt); \
    }

#define OP_MD_KEEP_PTBYTE(v) (void)0

/* Types 0x10, 0x20 and 0x22 skip two quadwords before the records.
 * Only the 0x22 path reads the extra TEX0 and primitive data here. */
typedef struct {
    OmdPrimH header;
    u64 tex0;
    u64 primitive;
} OmdExtendedGroup;

u8 *op_md_prim_ot(OmdH *omd, OpMdDrawReq *reqArg)
{
    u32 stackPad[8]; /* DEBT(PADDING): 0x0..0x1F($sp) — preserve original 0x150 stack frame */
    u8 mtxBuf[0x80]; /* 0x20..0x9F($sp) */
    u32 savedPacket; /* 0xA0($sp) — used by OP_MD_DRAW_OT_QUAD_TEX* */
    u8 *reqPtr = (u8 *)reqArg;
    u8 *spr2;
    u8 *vtxBuf;
    u8 *spr;
    OpMdDrawReq *reqBuf;
    u8 *normBuf;
    s32 count;
    OmdPrimH *prim;
    int spIdx;

    (void)stackPad;

    if (op_md_packet_size_check(omd, EE_GET(u8 *, reqArg->packet), 1) != 0) {
        return EE_GET(u8 *, reqArg->packet);
    }

    spIdx = g_OpScratchStackIdx;
    {
        EE_PTR(u8) *spTab = g_OpScratchStack.cursor;
        u8 *nextSpr;
        spr = EE_GET(u8 *, spTab[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        nextSpr = spr + 0x2800;
        spr2 = spr;
        reqBuf = &MODEL_RENDER(spr)->state.request;
        spTab[spIdx] = EE_PUT(nextSpr);
    }

    OP_MD_COPY_REQUEST(reqBuf, reqPtr, 0);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.uv, reqPtr + 0x10, 1);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.matrix, reqPtr + 0x20, 2);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.viewMatrix, reqPtr + 0x30, 3);
    {
        u8 *src4 = reqPtr + 0x40;
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.x40, src4, 4);
    }
    reqPtr = (u8 *)reqBuf;
    MMI_SQ_ZERO(0x1E0, spr2);
    {
        uptr p34 = (uptr)EE_GET(u8 *, reqBuf->packet);
        uptr mask = EE_ADDRESS_MASK & ~(uptr)0x3F;
        void *points = EE_GET(struct T6_LtPt *, reqBuf->geometry.tables.points);
        p34 = (p34 + 0x3F) & mask;
        reqBuf->packet = EE_PUT((u8 *)p34);
        OP_MD_RESOLVE_GEOMETRY(reqBuf, omd, points);
    }

    OP_MD_SETUP_COLOR_SPECULAR(reqBuf, spr2);

    {
        s32 vc = omd->vc;
        u8 *vb = EE_GET(void *, reqBuf->workBuffer);
        u8 *nb = vb + (vc << 4);
        u32 flags;
        u8 *nbOut;
        u8 *vbOut;
        s32 primOfs;
        u32 blendVal;
        MODEL_RENDER(spr)->vertices = EE_PUT(vb);
        MODEL_RENDER(spr)->normals = EE_PUT(nb);
        flags = reqBuf->flags;
        if (!(flags & 0x40)) {
            {
                u32 omd0 = omd->flag;
                if ((flags | omd0) & 0x400) {
                    OP_MD_TRANSFORM_VERTS_DUAL(omd, reqPtr, spr2);
                } else {
                    OP_MD_TRANSFORM_VERTS_ONE8(omd, reqPtr, spr2);
                }
            }
            if (omd->nc != 0) {
                u32 f20 = flags & 0x20;
                if (f20 == 0) {
                    u8 *nbDst = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
                    op_matrix_light4_vector(mtxBuf, EE_GET(struct Vec4 *, reqBuf->lightPositions), EE_GET(void *, reqBuf->localMatrix));
                    OP_MD_LOAD_LIGHT_MATRICES(mtxBuf, reqBuf);
                    {
                        s32 ncnt = omd->nc;
                        u8 *nsrc = EE_GET(void *, reqBuf->geometry.tables.normals);
                        if (ncnt > 0) {
                            nbOut = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
                            vbOut = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
                            primOfs = omd->pa;
                            blendVal = reqBuf->drawId;
                            do {
                                OP_MD_LIGHT_NORMAL_S16(nsrc, nbDst);
                                nbDst += 0x10;
                                nsrc += 6;
                                ncnt--;
                            } while (ncnt > 0);
                            goto gs_setup; /* DEBT(GOTO): preserve ee-gcc CFG */
                        }
                    }
                }
            }
            nbOut = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
            vbOut = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
            primOfs = omd->pa;
            blendVal = reqBuf->drawId;
            goto gs_setup; /* DEBT(GOTO): preserve ee-gcc CFG */
        } else {
            op_md_vertex_point4_s16(omd, reqBuf, spr);
        }

        nbOut = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
        vbOut = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
        primOfs = omd->pa;
        blendVal = reqBuf->drawId;

    gs_setup:
        {
            GsEnvPacket *env0;
            GsEnvPacket *env1;
            u64 g0 = 0x5000000000008001ULL;
            u64 e5 = 0xEEEEEULL;
            u64 c6 = 6ULL;

            vtxBuf = vbOut;
            normBuf = nbOut;
            prim = (OmdPrimH *)((u8 *)omd + primOfs);
            env0 = &g_GsEnvInitPacket;
            env1 = &g_OpMdGsEnvPacket;
            MODEL_DRAW(spr)->gif[0] = g0;
            MODEL_DRAW(spr)->gif[1] = e5;
            MODEL_DRAW(spr)->tex0.reg = c6;

            if (blendVal != 0) {
                MODEL_DRAW(spr)->blend.alpha = MODEL_ALPHA(reqBuf);
                MODEL_DRAW(spr)->blend.fix = MODEL_ALPHA_FIX(reqBuf);
            } else {
                MODEL_DRAW(spr)->blend.alpha = omd->blend.bytes.alpha;
                MODEL_DRAW(spr)->blend.fix = omd->blend.bytes.alphafix;
            }
            MODEL_DRAW(spr)->blend.reg = 0x42ULL;
            MODEL_FULL(spr)->test = gsEnvQuad(&env1->test);
            MODEL_FULL(spr)->zbuf = gsEnvQuad(&env0->zbuf);
            if (omd->flag & 4) {
                MODEL_FULL(spr)->clamp.data = 0ULL;
            } else {
                MODEL_FULL(spr)->clamp.data = 5ULL;
            }
            {
                u64 c8 = 8ULL;
                ModelClipData *clipTab = &g_OpClipBounds;
                MODEL_FULL(spr)->clamp.reg = c8;
                OP_MD_LOAD_CLIP_BOUNDS(clipTab);
                MODEL_RENDER(spr)->orderingTable = EE_PUT(g_OpModelOrderingTable);
            }
        }
    }

    {
        u32 ptByte = (u8)prim->ptype;
        OP_MD_WAIT_SPR_DMA(ptByte);
    next_prim:
        switch ((s8)ptByte) {
            case OMD_G3:
            case OMD_G3L:
                {
                    u64 dmaTag = 0x20000009ULL;
                    u64 tag0 = 0x8025C00000008001ULL;
                    u64 reglist;
                    MODEL_DRAW(spr)->dma[0] = dmaTag;
                    reglist = 0x414141EEULL;
                    MODEL_RENDER(spr)->primitiveTag.control = tag0;
                    MODEL_RENDER(spr)->primitiveTag.registers = reglist;
                }
                {
                    OpDrawStats *st = &g_OpDrawStats;
                    s32 c = st->submittedTriangles;
                    s32 litVal = OMD_G3L;
                    s32 pt;
                    count = prim->pc;
                    st->submittedTriangles = c + count;
                    pt = prim->ptype;
                    prim++;
                    if (pt == litVal) {
                        goto lit_tri_untex; /* DEBT(GOTO): preserve ee-gcc CFG */
                    }
                }
                OP_MD_DRAW_OT_TRI_UNTEX(prim, count, spr2, vtxBuf, normBuf);
                ptByte = (u8)prim->ptype;
                goto tail_0; /* DEBT(GOTO): preserve ee-gcc CFG */

        case OMD_GT3:
        case OMD_GT3L:
            MODEL_DRAW(spr)->dma[0] = 0x2000000DULL;
            MODEL_RENDER(spr)->primitiveTag.control = 0xC02DC00000008001ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412EEEULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
            MODEL_DRAW(spr)->tex0.reg = 6ULL;
            {
                u32 *texTab = g_OpTexSizeTable;
                u32 scrollU = opUvOffset(&reqBuf->uv.offset.u);
                u32 scrollV = opUvOffset(&reqBuf->uv.offset.v);
                OP_MD_OT_UV_SCROLL(spr2, texTab, scrollU, scrollV);
            }
            count = prim->pc;
            {
                OpDrawStats *st = &g_OpDrawStats;
                st->submittedTriangles += count;
            }
            {
                s32 pt = prim->ptype;
                prim++;
                if (pt == OMD_GT3L) {
                    goto lit_tri_tex; /* DEBT(GOTO): preserve ee-gcc CFG */
                }
            }
            OP_MD_DRAW_OT_TRI_TEX(prim, count, spr2, vtxBuf, normBuf);
            ptByte = (u8)prim->ptype;
            goto tail_2; /* DEBT(GOTO): preserve ee-gcc CFG */

        case OMD_G4:
        case OMD_G4L:
            MODEL_DRAW(spr)->dma[0] = 0x2000000BULL;
            MODEL_RENDER(spr)->primitiveTag.control = 0xA026400000008001ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = 0x41414141EEULL;
            count = prim->pc;
            g_OpDrawStats.submittedQuads += count;
            {
                s32 pt = prim->ptype;
                prim++;
                if (pt == OMD_G4L) {
                    goto lit_quad_untex; /* DEBT(GOTO): preserve ee-gcc CFG */
                }
            }
            OP_MD_DRAW_OT_QUAD_UNTEX(prim, count, spr2, vtxBuf, normBuf);
            ptByte = (u8)prim->ptype;
            goto tail_4; /* DEBT(GOTO): preserve ee-gcc CFG */

        case OMD_GT4:
        case OMD_GT4L:
            MODEL_DRAW(spr)->dma[0] = 0x20000010ULL;
            MODEL_RENDER(spr)->primitiveTag.control = 0xF02E400000008001ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412412EEEULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
            MODEL_DRAW(spr)->tex0.reg = 6ULL;
            {
                u32 *texTab = g_OpTexSizeTable;
                u32 scrollU = opUvOffset(&reqBuf->uv.offset.u);
                u32 scrollV = opUvOffset(&reqBuf->uv.offset.v);
                OP_MD_OT_UV_SCROLL(spr2, texTab, scrollU, scrollV);
            }
            count = prim->pc;
            {
                s32 c = g_OpDrawStats.submittedQuads;
                u32 *savePtr = &savedPacket;
                u32 packetWord;
                s32 pt;
                s32 litVal;
                g_OpDrawStats.submittedQuads = c + count;
                packetWord = modelPacketWord(spr2);
                *savePtr = packetWord;
                pt = prim->ptype;
                litVal = OMD_GT4L;
                prim++;
                if (pt == litVal) {
                    goto lit_quad_tex; /* DEBT(GOTO): preserve ee-gcc CFG */
                }
            }
            OP_MD_DRAW_OT_QUAD_TEX(prim, count, spr2, vtxBuf, normBuf);
            ptByte = (u8)prim->ptype;
            goto tail_6; /* DEBT(GOTO): preserve ee-gcc CFG */

        tail_0:
            if (*(volatile u32 *)EE_ADDR(0x1000D000) & 0x100) { /* volatile: DMA D8_CHCR (fromSPR) (HW MMIO) */
                goto tail_0; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
            OP_MD_RESTORE_S012(spr2);
            OP_MD_KEEP_PTBYTE(ptByte);
            goto next_prim; /* DEBT(GOTO): preserve ee-gcc CFG */

        lit_tri_untex:
            OP_MD_DRAW_OT_TRI_UNTEX_LIT(prim, count, spr2, vtxBuf, normBuf);
            ptByte = (u8)prim->ptype;
            OP_MD_WAIT_SPR_DMA(ptByte);
            OP_MD_RESTORE_S012(spr2);
            goto next_prim; /* DEBT(GOTO): preserve ee-gcc CFG */

        tail_2:
            if (*(volatile u32 *)EE_ADDR(0x1000D000) & 0x100) { /* volatile: DMA D8_CHCR (fromSPR) (HW MMIO) */
                goto tail_2; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
            OP_MD_RESTORE_S012(spr2);
            OP_MD_KEEP_PTBYTE(ptByte);
            goto next_prim; /* DEBT(GOTO): preserve ee-gcc CFG */

        lit_tri_tex:
            OP_MD_DRAW_OT_TRI_TEX_LIT(prim, count, spr2, vtxBuf, normBuf);
            ptByte = (u8)prim->ptype;
            OP_MD_WAIT_SPR_DMA(ptByte);
            OP_MD_RESTORE_S012(spr2);
            goto next_prim; /* DEBT(GOTO): preserve ee-gcc CFG */

        tail_4:
            if (*(volatile u32 *)EE_ADDR(0x1000D000) & 0x100) { /* volatile: DMA D8_CHCR (fromSPR) (HW MMIO) */
                goto tail_4; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
            OP_MD_RESTORE_S012(spr2);
            OP_MD_KEEP_PTBYTE(ptByte);
            goto next_prim; /* DEBT(GOTO): preserve ee-gcc CFG */

        lit_quad_untex:
            OP_MD_DRAW_OT_QUAD_UNTEX_LIT(prim, count, spr2, vtxBuf, normBuf);
            ptByte = (u8)prim->ptype;
            OP_MD_WAIT_SPR_DMA(ptByte);
            OP_MD_RESTORE_S012(spr2);
            goto next_prim; /* DEBT(GOTO): preserve ee-gcc CFG */

        tail_6:
            if (*(volatile u32 *)EE_ADDR(0x1000D000) & 0x100) { /* volatile: DMA D8_CHCR (fromSPR) (HW MMIO) */
                goto tail_6; /* DEBT(GOTO): preserve ee-gcc CFG */
            }
            OP_MD_RESTORE_S012(spr2);
            OP_MD_KEEP_PTBYTE(ptByte);
            goto next_prim; /* DEBT(GOTO): preserve ee-gcc CFG */

        lit_quad_tex:
            OP_MD_DRAW_OT_QUAD_TEX_LIT(prim, count, spr2, vtxBuf, normBuf);
            ptByte = (u8)prim->ptype;
            OP_MD_WAIT_SPR_DMA(ptByte);
            OP_MD_RESTORE_S012(spr2);
            goto next_prim; /* DEBT(GOTO): preserve ee-gcc CFG */

        default:
            break;
        }
    }

    {
        s32 s1e0 = MODEL_RENDER(spr)->triangles;
        OpDrawStats *st = &g_OpDrawStats;
        s32 c4 = st->drawnTriangles;
        s32 idx = g_OpScratchStackIdx;
        c4 += s1e0;
        {
            s32 c3 = st->drawnQuads;
            st->drawnTriangles = c4;
            idx--;
            {
                s32 s1e4 = MODEL_RENDER(spr)->quads;
                g_OpScratchStackIdx = idx;
                c3 += s1e4;
                st->drawnQuads = c3;
            }
        }
    }
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet);
}

u8 *op_md_prim_ot_fog(OmdH *omd, OpMdDrawReq *reqArg)
{
    volatile u32 savedPacket; /* volatile: 0x0($sp) slot read/written directly by OP_MD_DRAW_OT_FOG_QUAD_TEX asm */
    u8 *reqPtr = (u8 *)reqArg;
    u8 *spr2;
    u8 *spr;
    u8 *vtxBuf;
    OpMdDrawReq *reqBuf;
    u8 *fogBuf;
    s32 count;
    OmdPrimH *prim;
    int spIdx;
    u8 *vbTmp;
    u8 *fbTmp;
    sptr ptShift;
    sptr r3;
    void *r5;

    if (op_md_packet_size_check(omd, EE_GET(u8 *, reqArg->packet), 1) != 0) {
        return EE_GET(u8 *, reqArg->packet);
    }

    spIdx = g_OpScratchStackIdx;
    {
        r5 = g_OpScratchStack.cursor;
        spr = EE_GET(u8 *, ((EePtr *)r5)[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        r3 = (sptr)(spr + 0x2800);
        spr2 = spr;
        reqBuf = &MODEL_RENDER(spr)->state.request;
        ((EePtr *)r5)[spIdx] = EE_PUT((u8 *)r3);
    }

    OP_MD_COPY_REQUEST(reqBuf, reqPtr, 0);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.uv, reqPtr + 0x10, 1);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.matrix, reqPtr + 0x20, 2);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.viewMatrix, reqPtr + 0x30, 3);
    {
        u8 *src4 = reqPtr + 0x40;
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.x40, src4, 4);
    }
    reqPtr = (u8 *)reqBuf;
    MMI_SQ_ZERO(0x1E0, spr2);
    {
        uptr mask = EE_ADDRESS_MASK & ~(uptr)0x3F;
        void *points = EE_GET(struct T6_LtPt *, reqBuf->geometry.tables.points);
        ptShift = (sptr)EE_GET(u8 *, reqBuf->packet);
        ptShift = ((uptr)ptShift + 0x3F) & mask;
        reqBuf->packet = EE_PUT((u8 *)ptShift);
        OP_MD_RESOLVE_GEOMETRY(reqBuf, omd, points);
    }

    OP_MD_SETUP_COLOR_SPECULAR(reqBuf, spr2);

    {
        u8 *vb = EE_GET(void *, reqBuf->workBuffer);
        u8 *fogTab = g_OpFogParam;
        s32 vc;
        u8 *fb;
        MODEL_RENDER(spr)->vertices = EE_PUT(vb);
        vc = omd->vc;
        fb = vb + (vc << 4);
        MODEL_RENDER(spr)->fog = EE_PUT(fb);
        vbTmp = vb;
        fbTmp = fb;
        OP_MD_TRANSFORM_VERTS_S16_FOG(omd, reqPtr, spr2, fogTab);
    }

    {
        GsEnvPacket *env0 = &g_GsEnvInitPacket;
        GsEnvPacket *env1 = &g_OpMdGsEnvPacket;

        MODEL_DRAW(spr)->gif[0] = 0x5000000000008001ULL;
        MODEL_DRAW(spr)->gif[1] = 0xEEEEEULL;
        MODEL_DRAW(spr)->tex0.reg = 6ULL;
        {
            s32 primOfs = omd->pa;
            prim = (OmdPrimH *)((u8 *)omd + primOfs);
            vtxBuf = vbTmp;
            fogBuf = fbTmp;
            if ((s16)reqBuf->drawId != 0) {
                MODEL_DRAW(spr)->blend.alpha = MODEL_ALPHA(reqBuf);
                MODEL_DRAW(spr)->blend.fix = MODEL_ALPHA_FIX(reqBuf);
            } else {
                MODEL_DRAW(spr)->blend.alpha = omd->blend.bytes.alpha;
                MODEL_DRAW(spr)->blend.fix = omd->blend.bytes.alphafix;
            }
        }
        MODEL_DRAW(spr)->blend.reg = 0x42ULL;
        MODEL_FULL(spr)->test = gsEnvQuad(&env1->test);
        MODEL_FULL(spr)->zbuf = gsEnvQuad(&env0->zbuf);
        if (omd->flag & 4) {
            MODEL_FULL(spr)->clamp.data = 0ULL;
        } else {
            MODEL_FULL(spr)->clamp.data = 5ULL;
        }
        {
            u64 c8 = 8ULL;
            MODEL_FULL(spr)->clamp.reg = c8;
        }
    }

    {
        ModelClipData *clipTab = &g_OpClipBounds;
        OP_MD_LOAD_CLIP_BOUNDS(clipTab);
    }
    MODEL_RENDER(spr)->orderingTable = EE_PUT(g_OpModelOrderingTable);
    {
        u32 ptByte = (u8)prim->ptype;
        OP_MD_WAIT_SPR_DMA(ptByte);
    next_prim:
        switch ((s8)ptByte) {
        case OMD_G3:
            break;
        case OMD_GT3:
            goto case_2; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        case OMD_G4:
            goto case_4; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        case OMD_GT4:
            goto case_6; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        default:
            goto done_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
            MODEL_DRAW(spr)->dma[0] = 0x20000009ULL;
            MODEL_RENDER(spr)->primitiveTag.control = 0x8035C00000008001ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = 0x414141EEULL;
            count = prim->pc;
            {
                r5 = &g_OpDrawStats;
                ptShift = ((OpDrawStats *)r5)->submittedTriangles;
                ((OpDrawStats *)r5)->submittedTriangles = ptShift + count;
            }
            prim++;
            OP_MD_DRAW_OT_FOG_TRI_UNTEX(prim, count, spr2, vtxBuf, fogBuf);
            ptByte = (u8)prim->ptype;
            goto tail_0; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

        case_2:
            MODEL_DRAW(spr)->dma[0] = 0x2000000DULL;
            MODEL_RENDER(spr)->primitiveTag.control = 0xC03DC00000008001ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412EEEULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
            MODEL_DRAW(spr)->tex0.reg = 6ULL;
            {
                u32 *texTab = g_OpTexSizeTable;
                u32 scrollU = opUvOffset(&reqBuf->uv.offset.u);
                u32 scrollV = opUvOffset(&reqBuf->uv.offset.v);
                OP_MD_OT_UV_SCROLL(spr2, texTab, scrollU, scrollV);
            }
            count = prim->pc;
            {
                OpDrawStats *st = &g_OpDrawStats;
                ptShift = st->submittedTriangles;
                st->submittedTriangles = ptShift + count;
            }
            prim++;
            OP_MD_DRAW_OT_FOG_TRI_TEX(prim, count, spr2, vtxBuf, fogBuf);
            ptByte = (u8)prim->ptype;
            goto tail_2; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

        case_4:
            MODEL_DRAW(spr)->dma[0] = 0x2000000BULL;
            MODEL_RENDER(spr)->primitiveTag.control = 0xA036400000008001ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = 0x41414141EEULL;
            count = prim->pc;
            ptShift = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = ptShift + count;
            OP_MD_DRAW_OT_FOG_QUAD_UNTEX(prim, count, spr2, vtxBuf, fogBuf);
            ptByte = (u8)prim->ptype;
            goto tail_4; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

        case_6:
            MODEL_DRAW(spr)->dma[0] = 0x20000010ULL;
            MODEL_RENDER(spr)->primitiveTag.control = 0xF03E400000008001ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412412EEEULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
            MODEL_DRAW(spr)->tex0.reg = 6ULL;
            {
                u32 *texTab = g_OpTexSizeTable;
                u32 scrollU = opUvOffset(&reqBuf->uv.offset.u);
                u32 scrollV = opUvOffset(&reqBuf->uv.offset.v);
                OP_MD_OT_UV_SCROLL(spr2, texTab, scrollU, scrollV);
            }
            count = prim->pc;
            {
                r3 = g_OpDrawStats.submittedQuads;
                g_OpDrawStats.submittedQuads = r3 + count;
            }
            {
                u32 packetWord = modelPacketWord(spr2);
                savedPacket = packetWord;
            }
            prim++;
            OP_MD_DRAW_OT_FOG_QUAD_TEX(prim, count, spr2, vtxBuf, fogBuf);
            ptByte = (u8)prim->ptype;
            goto tail_6; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

        tail_0:
            do {
            } while (*(volatile u32 *)EE_ADDR(0x1000D000) & 0x100); /* volatile: DMA D8_CHCR (fromSPR) (HW MMIO) */
            OP_MD_RESTORE_S012(spr2);
            OP_MD_KEEP_PTBYTE(ptByte);
            goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

        tail_2:
            do {
            } while (*(volatile u32 *)EE_ADDR(0x1000D000) & 0x100); /* volatile: DMA D8_CHCR (fromSPR) (HW MMIO) */
            OP_MD_RESTORE_S012(spr2);
            OP_MD_KEEP_PTBYTE(ptByte);
            goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

        tail_4:
            do {
            } while (*(volatile u32 *)EE_ADDR(0x1000D000) & 0x100); /* volatile: DMA D8_CHCR (fromSPR) (HW MMIO) */
            OP_MD_RESTORE_S012(spr2);
            OP_MD_KEEP_PTBYTE(ptByte);
            goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

        tail_6:
            do {
            } while (*(volatile u32 *)EE_ADDR(0x1000D000) & 0x100); /* volatile: DMA D8_CHCR (fromSPR) (HW MMIO) */
            OP_MD_RESTORE_S012(spr2);
            OP_MD_KEEP_PTBYTE(ptByte);
            goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

        done_prim:;
    }
    {
        s32 s1e0 = MODEL_RENDER(spr)->triangles;
        g_OpDrawStats.drawnTriangles += s1e0;
    }
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    {
        s32 idx = g_OpScratchStackIdx;
        g_OpScratchStackIdx = idx - 1;
    }
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet) + 0x40;
}

u8 *op_md_path3(OmdH *model, OpMdDrawReq *req)
{
    u32 stackPad[8]; /* DEBT(PADDING): 0x0..0x1F($sp) — preserve original 0x150 stack frame */
    u8 mtxBuf[0x80]; /* 0x20..0x9F($sp) */
    volatile u_long128 savedT9; /* volatile: 0xA0..0xAF($sp) slot spilled/restored directly by inline asm across func_002B37A0 */
    uptr vcnt;
    u8 *nbS1;
    OmdH *omd;
    sptr ncnt;
    s32 count;
    OmdPrimH *prim;
    u8 *spr2;
    u8 *vtxBuf;
    u8 *spr;
    u8 *normBuf;
    OpMdDrawReq *reqBuf;
    int spIdx;
    s32 tmp2;

    (void)stackPad;
    HOST_ONLY(reqBuf = req; omd = model;)
    (reqBuf = req, omd = model);

    spIdx = g_OpScratchStackIdx;
    {
        EE_PTR(u8) *spTab = g_OpScratchStack.cursor;
        spr = EE_GET(u8 *, spTab[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        spr2 = spr;
        spTab[spIdx] = EE_PUT(spr + 0x1800);
    }
    reqBuf = op_md_spr_init(omd, reqBuf, spr);
    MMI_SQ_ZERO(0x1E0, spr2);

    OP_MD_SETUP_COLOR_SPECULAR(reqBuf, spr2);

    {
        u8 *vb = EE_GET(void *, reqBuf->workBuffer);
        u8 *nb;
        u32 flags;
        u8 *nbOut;
        u8 *vbOut;
        tmp2 = omd->vc;
        vcnt = (u16)omd->vc;
        nb = vb + (tmp2 << 4);
        MODEL_RENDER(spr)->vertices = EE_PUT(vb);
        MODEL_RENDER(spr)->normals = EE_PUT(nb);
        flags = reqBuf->flags;
        if (!(flags & 0x40)) {
            {
                u32 omd0 = omd->flag;
                if ((flags | omd0) & 0x400) {
                    OP_MD_TRANSFORM_VERTS_DUAL(omd, reqBuf, spr2);
                } else {
                    OP_MD_TRANSFORM_VERTS_ONE8(omd, reqBuf, spr2);
                }
            }
            if (omd->nc != 0) {
                u32 f20 = flags & 0x20;
                if (f20 == 0) {
                    vcnt = (uptr)mtxBuf;
                    nbS1 = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
                    op_matrix_light4_vector((u8 *)vcnt, EE_GET(struct Vec4 *, reqBuf->lightPositions), EE_GET(void *, reqBuf->localMatrix));
                    OP_MD_LOAD_LIGHT_MATRICES((u8 *)vcnt, reqBuf);
                    {
                        u8 *nsrc = EE_GET(void *, reqBuf->geometry.tables.normals);
                        ncnt = omd->nc;
                        if (ncnt > 0) {
                            nbOut = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
                            vbOut = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
                            tmp2 = omd->pa;
                            do {
                                OP_MD_LIGHT_NORMAL_S16(nsrc, nbS1);
                                nbS1 += 0x10;
                                nsrc += 6;
                                ncnt--;
                            } while (ncnt > 0);
                            prim = (OmdPrimH *)((u8 *)omd + tmp2);
                            goto after_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
                        }
                    }
                } else {
                    op_md_white_vectors(omd, (sptr)reqBuf, spr);
                }
            }
        } else {
            u32 omd0 = omd->flag;
            u8 *vbT7 = vb;
            u32 chk400 = (flags | omd0) & 0x400;
            nbS1 = nb;
            if (chk400 == 0) {
                goto call_14d8; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
            {
                u32 chk8 = omd0 & 8;
                if (chk8 == 0) {
                    goto call_17f0; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
                }
                OP_MD_SKIN_TRANSFORM_AND_LIGHT(reqBuf, omd, vcnt, nbS1, vbT7);
                nbOut = nbS1;
                vbOut = vb;
                tmp2 = omd->pa;
                prim = (OmdPrimH *)((u8 *)omd + tmp2);
                goto after_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            call_17f0:
                op_md_vertex_point4_float(omd, reqBuf, spr);
                goto load_clip; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
        call_14d8:
            op_md_vertex_point4_s16(omd, reqBuf, spr);
        }

    load_clip:
        nbOut = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
        vbOut = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
        tmp2 = omd->pa;
        prim = (OmdPrimH *)((u8 *)omd + tmp2);

    after_prim:
        vtxBuf = vbOut;
        normBuf = nbOut;
        OP_MD_LOAD_CLIP_BOUNDS(&g_OpClipBounds);
    }

    {
        u64 reglist8;
        OpDrawStats *st;

next_prim:
    switch (prim->ptype) {
    case OMD_G3:
    case OMD_G3L:
        {
            u64 tag0Local = 0x6025C00000008001ULL;
            reglist8 = 0x414141ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0Local;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist8;
        }
        OP_MD_KICK_STATE(spr2);
        {
            s32 litVal;
            s32 c;
            s32 pt;
            count = prim->pc;
            st = &g_OpDrawStats;
            litVal = OMD_G3L;
            c = st->submittedTriangles;
            st->submittedTriangles = c + count;
            pt = prim->ptype;
            prim++;
            if (pt == litVal) {
                goto lit_tri_untex; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
        }
        OP_MD_DRAW_DIRECT_TRI_UNTEX(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT3:
    case OMD_GT3L:
        {
            MODEL_RENDER(spr)->primitiveTag.control = 0x902DC00000008001ULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412ULL;
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
            ncnt = (sptr)g_OpTexSizeTable;
            OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, (u32 *)ncnt, reqBuf);
        }
        {
            s32 litVal;
            s32 c;
            s32 pt;
            count = prim->pc;
            st = &g_OpDrawStats;
            litVal = OMD_GT3L;
            c = st->submittedTriangles;
            st->submittedTriangles = c + count;
            pt = prim->ptype;
            prim++;
            if (pt == litVal) {
                goto lit_tri_tex; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
        }
        OP_MD_DRAW_DIRECT_TRI_TEX(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_G4:
    case OMD_G4L:
        {
            u64 tag0Local = 0x8026400000008001ULL;
            reglist8 = 0x41414141ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0Local;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist8;
        }
        OP_MD_KICK_STATE(spr2);
        {
            s32 c;
            s32 litVal;
            s32 pt;
            count = prim->pc;
            c = g_OpDrawStats.submittedQuads;
            litVal = OMD_G4L;
            c += count;
            g_OpDrawStats.submittedQuads = c;
            pt = prim->ptype;
            prim++;
            if (pt == litVal) {
                goto lit_quad_untex; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
        }
        OP_MD_DRAW_DIRECT_QUAD_UNTEX(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT4:
    case OMD_GT4L:
        {
            MODEL_RENDER(spr)->primitiveTag.control = 0xC02E400000008001ULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412412ULL;
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
            ncnt = (sptr)g_OpTexSizeTable;
            OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, (u32 *)ncnt, reqBuf);
        }
        {
            s32 c;
            s32 litVal;
            s32 pt;
            count = prim->pc;
            c = g_OpDrawStats.submittedQuads;
            litVal = OMD_GT4L;
            c += count;
            g_OpDrawStats.submittedQuads = c;
            pt = prim->ptype;
            prim++;
            if (pt == litVal) {
                goto lit_quad_tex; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
        }
        OP_MD_DRAW_DIRECT_QUAD_TEX(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case 0x20:
        {
            s32 cnt20 = prim->pc;
            if (cnt20 == 0) {
                prim += sizeof(OmdExtendedGroup) / sizeof(*prim);
                goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
            {
                u64 tag0Local = 0x6025C00000008001ULL;
                reglist8 = 0x414141ULL;
                MODEL_RENDER(spr)->primitiveTag.control = tag0Local;
                MODEL_RENDER(spr)->primitiveTag.registers = reglist8;
            }
            OP_MD_KICK_STATE(spr2);
            {
                count = cnt20;
                st = &g_OpDrawStats;
                prim += sizeof(OmdExtendedGroup) / sizeof(*prim);
                tmp2 = st->submittedTriangles;
                st->submittedTriangles = tmp2 + count;
            }
        }
        OP_MD_DRAW_DIRECT_TRI_UNTEX_20(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case 0x22:
        if (prim->pc == 0) {
            prim += sizeof(OmdExtendedGroup) / sizeof(*prim);
            goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
        {
            MODEL_RENDER(spr)->primitiveTag.control = 0x902DC00000008001ULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412ULL;
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        }
        {
            u32 *texTabLocal = g_OpTexSizeTable;
            u32 scrollU = opUvOffset(&reqBuf->uv.offset.u);
            u32 scrollV = opUvOffset(&reqBuf->uv.offset.v);
            OP_MD_OT_UV_SCROLL(spr2, texTabLocal, scrollU, scrollV);
        }
        {
            u64 dma76 = 0x70000006ULL;
            u64 p10;
            u64 six;
            MODEL_DRAW(spr)->dma[0] = dma76;
            MODEL_DRAW(spr)->gif[0] = 0x5000000000008001ULL;
            MODEL_EXTRA(spr)->primitive.data = ((OmdExtendedGroup *)prim)->primitive;
            p10 = ((OmdExtendedGroup *)prim)->tex0;
            if (p10 == 0) {
                p10 = ((ModelPackedTex *)spr)->tex0.data;
            }
            six = 6ULL;
            MODEL_EXTRA(spr)->tex0.data = p10;
            MODEL_EXTRA(spr)->tex0.reg = six;
        }
        {
            /* Saves the EE over the call below. */
            EE_ONLY(u_long128 t9;)
            EE_ONLY(savedT9 = t9;)
        }
        func_002B37A0();
        OP_MD_KICK_STATE(spr2);
        {
            st = &g_OpDrawStats;
            count = prim->pc;
            prim += sizeof(OmdExtendedGroup) / sizeof(*prim);
            tmp2 = st->submittedTriangles;
            st->submittedTriangles = tmp2 + count;
        }
        OP_MD_DRAW_DIRECT_TRI_TEX_22(prim, count, spr2, vtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    lit_tri_untex:
        OP_MD_DRAW_DIRECT_TRI_UNTEX_LIT(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    lit_tri_tex:
        OP_MD_DRAW_DIRECT_TRI_TEX_LIT(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    lit_quad_untex:
        OP_MD_DRAW_DIRECT_QUAD_UNTEX_LIT(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    lit_quad_tex:
        OP_MD_DRAW_DIRECT_QUAD_TEX_LIT(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    default:
        break;
    }
    }

    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    OP_MD_WAIT_GIF_DMA();
    tmp2 = g_OpScratchStackIdx;
    g_OpScratchStackIdx = tmp2 - 1;
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet);
}

u8 *op_md_path3_fog(OmdH *omd, OpMdDrawReq *reqArg)
{
    u32 stackPad[40]; /* DEBT(PADDING): preserve original 0x130 leaf stack frame */
    u8 *reqPtr = (u8 *)reqArg;
    sptr count;
    u8 *vtxBuf;
    u8 *spr;
    OpMdDrawReq *reqBuf;
    u8 *fogBuf;
    OmdPrimH *prim;
    u8 *spr2;
    int spIdx;
    u8 *vbTmp;
    u8 *fbTmp;
    s32 tmp2;
    u64 reglist8;
    void *r5;

    (void)stackPad;

    spIdx = g_OpScratchStackIdx;
    {
        u8 *nextSpr;
        r5 = g_OpScratchStack.cursor;
        spr = EE_GET(u8 *, ((EePtr *)r5)[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        spr2 = spr;
        nextSpr = spr + 0x1800;
        reqBuf = &MODEL_RENDER(spr)->state.request;
        ((EePtr *)r5)[spIdx] = EE_PUT(nextSpr);
    }

    OP_MD_COPY_REQUEST(reqBuf, reqPtr, 0);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.uv, reqPtr + 0x10, 1);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.matrix, reqPtr + 0x20, 2);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.viewMatrix, reqPtr + 0x30, 3);
    {
        r5 = reqPtr + 0x40;
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.x40, (u8 *)r5, 4);
    }
    reqPtr = (u8 *)reqBuf;
    MMI_SQ_ZERO(0x1E0, spr2);

    {
        void *vp0 = (void *)EE_GET(struct T6_LtPt *, reqBuf->geometry.tables.points);
        void *vp = vp0;
        void *np;
        if (vp0 == 0) {
            tmp2 = omd->va;
            vp = (u8 *)omd + tmp2;
        }
        np = EE_GET(void *, reqBuf->geometry.tables.normals);
        if (np == 0) {
            np = (u8 *)omd + omd->na;
        }
        reqBuf->geometry.tables.points = EE_PUT(vp);
        reqBuf->geometry.tables.normals = EE_PUT(np);
    }

    OP_MD_SETUP_COLOR_SPECULAR(reqBuf, spr2);

    {
        u8 *vb = EE_GET(void *, reqBuf->workBuffer);
        u8 *fogTab = g_OpFogParam;
        u8 *fb;
        GsEnvPacket *env0;
        GsEnvPacket *env1;

        MODEL_RENDER(spr)->vertices = EE_PUT(vb);
        fb = vb + (omd->vc << 4);
        MODEL_RENDER(spr)->fog = EE_PUT(fb);
        OP_MD_TRANSFORM_VERTS_S16_FOG(omd, reqPtr, spr2, fogTab);
        vbTmp = vb;
        fbTmp = fb;

        {
            u64 g0;
            u64 d0;
            u64 r118;
            u64 r128;
            env0 = &g_GsEnvInitPacket;
            g0 = 0x4000000000008001ULL;
            d0 = 0x70000005ULL;
            MODEL_DRAW(spr)->gif[0] = g0;
            env1 = &g_OpMdGsEnvPacket;
            r118 = 0xEEEEULL;
            r128 = 6ULL;
            MODEL_DRAW(spr)->dma[0] = d0;
            MODEL_DRAW(spr)->gif[1] = r118;
            vtxBuf = vbTmp;
            MODEL_DRAW(spr)->tex0.reg = r128;
            fogBuf = fbTmp;
            MODEL_DRAW(spr)->dma[1] = 0ULL;
        }
        prim = (OmdPrimH *)((u8 *)omd + omd->pa);

        if ((s16)reqBuf->drawId != 0) {
            MODEL_DRAW(spr)->blend.alpha = MODEL_ALPHA(reqBuf);
            MODEL_DRAW(spr)->blend.fix = MODEL_ALPHA_FIX(reqBuf);
        } else {
            MODEL_DRAW(spr)->blend.alpha = omd->blend.bytes.alpha;
            MODEL_DRAW(spr)->blend.fix = omd->blend.bytes.alphafix;
        }
        MODEL_DRAW(spr)->blend.reg = 0x42ULL;
        if (reqBuf->flags & 8) {
            MODEL_COMPACT(spr)->zbuf = gsEnvQuad(&env1->zbuf);
        } else {
            MODEL_COMPACT(spr)->zbuf = gsEnvQuad(&env0->zbuf);
        }
        if (omd->flag & 4) {
            MODEL_COMPACT(spr)->clamp.data = 0ULL;
        } else {
            MODEL_COMPACT(spr)->clamp.data = 5ULL;
        }
        MODEL_COMPACT(spr)->clamp.reg = 8ULL;
    }

    OP_MD_LOAD_CLIP_BOUNDS(&g_OpClipBounds);

next_prim:
    switch (prim->ptype) {
    case OMD_G3:
        {
            u64 tag0 = 0x6035C00000008001ULL;
            reglist8 = 0x414141ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist8;
        }
        OP_MD_KICK_STATE(spr2);
        count = prim->pc;
        OP_MD_ADD_STAT_S8(submittedTriangles, count);
        prim++;
        OP_MD_DRAW_FOG_TRI_UNTEX(prim, count, spr2, vtxBuf, fogBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT3:
        MODEL_RENDER(spr)->primitiveTag.control = 0x903DC00000008001ULL;
        MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412ULL;
        MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        count = (sptr)g_OpTexSizeTable;
        OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, (u32 *)count, reqBuf);
        count = prim->pc;
        OP_MD_ADD_STAT_S8(submittedTriangles, count);
        prim++;
        OP_MD_DRAW_FOG_TRI_TEX(prim, count, spr2, vtxBuf, fogBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_G4:
        {
            u64 tag0 = 0x8036400000008001ULL;
            reglist8 = 0x41414141ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist8;
        }
        OP_MD_KICK_STATE(spr2);
        count = prim->pc;
        {
            s32 c = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = c + count;
        }
        OP_MD_DRAW_FOG_QUAD_UNTEX(prim, count, spr2, vtxBuf, fogBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT4:
        MODEL_RENDER(spr)->primitiveTag.control = 0xC03E400000008001ULL;
        MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412412ULL;
        MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        count = (sptr)g_OpTexSizeTable;
        OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, (u32 *)count, reqBuf);
        count = prim->pc;
        {
            s32 c = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = c + count;
        }
        OP_MD_DRAW_FOG_QUAD_TEX(prim, count, spr2, vtxBuf, fogBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    default:
        break;
    }

    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    OP_MD_WAIT_GIF_DMA();
    tmp2 = g_OpScratchStackIdx;
    g_OpScratchStackIdx = tmp2 - 1;
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet);
}

u8 *op_md_path3_clip(OmdH *omd, OpMdDrawReq *reqArg)
{
    void *r2_6_1;
    u8 *mvp;
    float *mtx;
    u8 *vertSrc;
    sptr count;
    u8 *spr2;
    u8 *spr;
    OpMdDrawReq *reqBuf;
    u32 keepS7;
    OmdPrimH *prim;
    u8 *rawVtxBuf;
    u32 tmp15;
    s32 tmp2;
    int spIdx;


    spIdx = g_OpScratchStackIdx;
    {
        u8 *nextSpr;
        r2_6_1 = g_OpScratchStack.cursor;
        spr = EE_GET(u8 *, ((EePtr *)r2_6_1)[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        spr2 = spr;
        nextSpr = spr + 0x1800;
        reqBuf = &MODEL_RENDER(spr)->state.request;
        ((EePtr *)r2_6_1)[spIdx] = EE_PUT(nextSpr);
    }

    {
        u8 *reqPtr = (u8 *)reqArg;
        OP_MD_COPY_REQUEST(reqBuf, reqPtr, 0);
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.uv, reqPtr + 0x10, 1);
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.matrix, reqPtr + 0x20, 2);
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.viewMatrix, reqPtr + 0x30, 3);
        {
            u8 *src4 = reqPtr + 0x40;
            OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.x40, src4, 4);
        }
    }
    MMI_SQ_ZERO(0x1E0, spr2);

    {
        u8 *vs = (void *)EE_GET(struct T6_LtPt *, reqBuf->geometry.tables.points);
        vertSrc = vs;
        if (vs == 0) {
            tmp2 = omd->va;
            vertSrc = (u8 *)omd + tmp2;
        }
    }
    {
        u8 *normSrc = EE_GET(void *, reqBuf->geometry.tables.normals);
        if (normSrc == 0) {
            normSrc = (u8 *)omd + omd->na;
        }
        reqBuf->geometry.tables.normals = EE_PUT(normSrc);
    }
    reqBuf->geometry.tables.points = EE_PUT((T6_LtPt *)vertSrc);

    tmp15 = reqBuf->color.packed;
    OP_MD_UNPACK_COLOR(tmp15);
    OP_MD_STORE_COLOR(spr2);
    {
        r2_6_1 = &reqBuf->specular;
        OP_MD_UNPACK_SPECULAR(r2_6_1, spr2);
    }

    mtx = MODEL_RENDER(spr)->clipMatrix.values;
    {
        float one = 1.0f;
        op_unit_m(mtx);
        MODEL_RENDER(spr)->clipMatrix.values[0] = one;
        mtx[5] = one;
        mtx[11] = one;
        mtx[15] = 0.0f;
        {
            float f1 = 1.000030517578125f;
            float f0 = -2.000030517578125f;
            mtx[10] = f1;
            mtx[14] = f0;
        }
        op_mul_m(mtx, mtx, EE_GET(void *, reqBuf->viewMatrix));
    }

    {
        u8 *scrBuf = EE_GET(void *, reqBuf->workBuffer);
        sptr vcnt;
        u8 *clipBuf;
        sptr tmp3;
        u32 gsFlag;
        mvp = EE_GET(void *, reqBuf->matrix);
        tmp15 = 0;

        MODEL_RENDER(spr)->normals = EE_PUT(scrBuf);
        {
            u_long128 q0;
            u_long128 q1;
            s32 sh5;
            q0 = *(u_long128 *)(mvp + 0x00);
            vcnt = omd->vc;
            /* DEBT(CAST): Direct member writes move the third row ahead of the model header load. */
            *(u_long128 *)(spr + offsetof(ModelRenderScratch, modelMatrix.row[0])) = q0;
            tmp3 = vcnt << 4;
            sh5 = vcnt << 5;
            q1 = *(u_long128 *)(mvp + 0x10);
            r2_6_1 = scrBuf + tmp3;
            clipBuf = scrBuf + sh5;
            MODEL_RENDER(spr)->vertices = EE_PUT(r2_6_1);
            *(u_long128 *)(spr + offsetof(ModelRenderScratch, modelMatrix.row[1])) = q1;
            MODEL_RENDER(spr)->clip = EE_PUT(clipBuf);
        }
        *(u_long128 *)(spr + offsetof(ModelRenderScratch, modelMatrix.row[2])) = *(u_long128 *)(mvp + 0x20);
        {
            u32 rf = reqBuf->flags;
            u32 of = omd->flag;
            u8 *src;
            u8 *dstScr;
            u8 *dstClip;
            u8 *dstRaw;
            *(u_long128 *)(spr + offsetof(ModelRenderScratch, modelMatrix.row[3])) = *(u_long128 *)(mvp + 0x30);
            if ((rf | of) & 0x400) {
                tmp3 = (sptr)mtx;
                src = vertSrc;
                dstScr = scrBuf;
                dstClip = clipBuf;
                dstRaw = r2_6_1;
                OP_MD_LOAD_CLIP_MTX(mvp, (float *)tmp3, tmp15);
                if (vcnt <= 0) {
                    goto f32_zero; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
                }
                {
                    s32 n = vcnt;
                    mtx = (float *)(sptr)omd->pa;
                    vcnt = (sptr)r2_6_1;
                    gsFlag = reqBuf->drawId;
                    do {
                        OP_MD_TRANSFORM_CLIP_VERT_F32(src, dstScr, dstRaw, dstClip);
                        src += 0x10;
                        dstScr += 0x10;
                        dstRaw += 0x10;
                        dstClip += 0x10;
                        n--;
                    } while (n > 0);
                    goto setup_gs; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
                }
            } else {
                tmp3 = (sptr)mtx;
                src = vertSrc;
                dstScr = scrBuf;
                dstClip = clipBuf;
                dstRaw = r2_6_1;
                OP_MD_LOAD_CLIP_MTX(mvp, (float *)tmp3, tmp15);
                tmp3 = vcnt;
                vcnt = (sptr)dstRaw;
                if (tmp3 <= 0) {
                    goto s16_zero; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
                }
                mtx = (float *)(sptr)omd->pa;
                gsFlag = reqBuf->drawId;
                do {
                    OP_MD_TRANSFORM_CLIP_VERT_S16(src, dstScr, dstRaw, dstClip);
                    src += 0x6;
                    dstScr += 0x10;
                    dstRaw += 0x10;
                    dstClip += 0x10;
                    tmp3--;
                } while (tmp3 > 0);
                goto setup_gs; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
        }

    f32_zero:
        vcnt = (sptr)r2_6_1;
        mtx = (float *)(sptr)omd->pa;
        gsFlag = reqBuf->drawId;
        goto setup_gs; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    s16_zero:
        mtx = (float *)(sptr)omd->pa;
        vcnt = (sptr)r2_6_1;
        gsFlag = reqBuf->drawId;

    setup_gs:
        {
            u64 dma75 = 0x70000005ULL;
            u64 g40 = 0x4000000000008001ULL;
            u64 regE = 0xEEEEULL;
            u64 six = 6ULL;
            GsEnvPacket *pCE0;
            GsEnvPacket *pD90;
            ModelClipData *clipTab;
            prim = (OmdPrimH *)((u8 *)omd + (sptr)mtx);
            rawVtxBuf = (u8 *)vcnt;
            pCE0 = &g_GsEnvInitPacket;
            pD90 = &g_OpMdGsEnvPacket;
            MODEL_DRAW(spr)->dma[0] = dma75;

            /* DEBT(FAKE): 31 empty statements extend the live range so GCC assigns fp to the clip address. */
#define PAD10 (void)0;     \
            PAD10 PAD10 PAD10 (void)0;
#undef PAD10
            MODEL_DRAW(spr)->gif[0] = g40;
            MODEL_DRAW(spr)->gif[1] = regE;
            MODEL_DRAW(spr)->tex0.reg = six;
            MODEL_DRAW(spr)->dma[1] = 0ULL;
            if (gsFlag != 0) {
                MODEL_DRAW(spr)->blend.alpha = MODEL_ALPHA(reqBuf);
                MODEL_DRAW(spr)->blend.fix = MODEL_ALPHA_FIX(reqBuf);
            } else {
                MODEL_DRAW(spr)->blend.alpha = omd->blend.bytes.alpha;
                MODEL_DRAW(spr)->blend.fix = omd->blend.bytes.alphafix;
            }
            MODEL_DRAW(spr)->blend.reg = 0x42ULL;
            if (reqBuf->flags & 8) {
                MODEL_COMPACT(spr)->zbuf = gsEnvQuad(&pD90->zbuf);
            } else {
                MODEL_COMPACT(spr)->zbuf = gsEnvQuad(&pCE0->zbuf);
            }
            if (omd->flag & 4) {
                MODEL_COMPACT(spr)->clamp.data = 0ULL;
            } else {
                MODEL_COMPACT(spr)->clamp.data = 5ULL;
            }
            MODEL_COMPACT(spr)->clamp.reg = 8ULL;
            clipTab = &g_OpClipBounds;
            OP_MD_LOAD_CLIP_BOUNDS(clipTab);
        }
    }

    {
        u64 reglist8;

next_prim:
    switch (prim->ptype) {
    case OMD_G3:
    case OMD_G3L:
        {
            u64 tag0Local = 0x2025C00000008000ULL;
            u64 tag1 = 0x2026C00000008000ULL;
            reglist8 = 0x41ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0Local;
            MODEL_RENDER(spr)->clipTag.control = tag1;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist8;
            MODEL_RENDER(spr)->clipTag.registers = reglist8;
        }
        OP_MD_KICK_STATE(spr2);
        count = prim->pc;
        {
            s32 c;
            mvp = (u8 *)&g_OpDrawStats;
            c = ((OpDrawStats *)mvp)->submittedTriangles;
            prim++;
            ((OpDrawStats *)mvp)->submittedTriangles = c + count;
        }
        OP_MD_DRAW_CLIP_TRI_UNTEX(prim, count, spr2, rawVtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT3:
    case OMD_GT3L:
        {
            u64 reglist = 0x412ULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_RENDER(spr)->primitiveTag.control = 0x302DC00000008000ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist;
            MODEL_RENDER(spr)->clipTag.control = 0x302EC00000008000ULL;
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
            MODEL_RENDER(spr)->clipTag.registers = reglist;
            count = (sptr)g_OpTexSizeTable;
            OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, (u32 *)count, reqBuf);
        }
        count = prim->pc;
        {
            s32 c;
            mvp = (u8 *)&g_OpDrawStats;
            c = ((OpDrawStats *)mvp)->submittedTriangles;
            prim++;
            ((OpDrawStats *)mvp)->submittedTriangles = c + count;
        }
        OP_MD_DRAW_CLIP_TRI_TEX(prim, count, spr2, rawVtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_G4:
    case OMD_G4L:
        {
            u64 tag0Local = 0x2026400000008000ULL;
            u64 tag1 = 0x2026C00000008000ULL;
            reglist8 = 0x41ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0Local;
            MODEL_RENDER(spr)->clipTag.control = tag1;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist8;
            MODEL_RENDER(spr)->clipTag.registers = reglist8;
        }
        OP_MD_KICK_STATE(spr2);
        count = prim->pc;
        {
            s32 c = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = c + count;
        }
        OP_MD_DRAW_CLIP_QUAD_UNTEX(prim, count, spr2, rawVtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT4:
    case OMD_GT4L:
        {
            u64 reglist = 0x412ULL;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_RENDER(spr)->primitiveTag.control = 0x302E400000008000ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist;
            MODEL_RENDER(spr)->clipTag.control = 0x302EC00000008000ULL;
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
            MODEL_RENDER(spr)->clipTag.registers = reglist;
            count = (sptr)g_OpTexSizeTable;
            OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, (u32 *)count, reqBuf);
        }
        count = prim->pc;
        {
            s32 c = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = c + count;
        }
        OP_MD_DRAW_CLIP_QUAD_TEX(prim, count, spr2, rawVtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    default:
        break;
    }
    }

    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    OP_MD_WAIT_GIF_DMA();
    {
        s32 idx = g_OpScratchStackIdx;
        g_OpScratchStackIdx = idx - 1;
    }
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet);
}

u8 *op_md_one8(OmdH *omd, OpMdDrawReq *reqArg)
{
    u32 stackPad[8]; /* DEBT(PADDING): preserve original 0x140 stack frame */
    u8 mtxBuf[0x80];
    u8 *reqPtr = (u8 *)reqArg;
    u8 *nbDst;
    u8 *spr2;
    u8 *vtxBuf;
    u8 *spr;
    OpMdDrawReq *reqBuf;
    u8 *normBuf;
    s32 count;
    OmdPrimH *prim;
    int spIdx;

    (void)stackPad;

    if (op_md_packet_size_check(omd, EE_GET(u8 *, reqArg->packet), 1) != 0) {
        return EE_GET(u8 *, reqArg->packet);
    }

    spIdx = g_OpScratchStackIdx;
    {
        EE_PTR(u8) *spTab = g_OpScratchStack.cursor;
        u8 *nextSpr;
        spr = EE_GET(u8 *, spTab[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        nextSpr = spr + 0x2800;
        spr2 = spr;
        reqBuf = &MODEL_RENDER(spr)->state.request;
        spTab[spIdx] = EE_PUT(nextSpr);
    }

    OP_MD_COPY_REQUEST(reqBuf, reqPtr, 0);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.uv, reqPtr + 0x10, 1);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.matrix, reqPtr + 0x20, 2);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.viewMatrix, reqPtr + 0x30, 3);
    {
        u8 *src4 = reqPtr + 0x40;
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.x40, src4, 4);
    }
    reqPtr = (u8 *)reqBuf;
    MMI_SQ_ZERO(0x1E0, spr2);
    {
        uptr pkt = (uptr)EE_GET(u8 *, reqBuf->packet) + 0x3F;
        void *points = EE_GET(struct T6_LtPt *, reqBuf->geometry.tables.points);
        reqBuf->packet = EE_PUT((u8 *)(pkt & (EE_ADDRESS_MASK & ~(uptr)0x3F)));
        OP_MD_RESOLVE_GEOMETRY(reqBuf, omd, points);
    }

    OP_MD_SETUP_COLOR_SPECULAR(reqBuf, spr2);

    {
        s32 vc = omd->vc;
        u8 *vb = EE_GET(void *, reqBuf->workBuffer);
        u8 *nb = vb + (vc << 4);
        u32 flags;
        u8 *vbOut;
        s32 primOfs;
        u32 blendVal;
        MODEL_RENDER(spr)->vertices = EE_PUT(vb);
        MODEL_RENDER(spr)->normals = EE_PUT(nb);
        flags = reqBuf->flags;
        if (!(flags & 0x40)) {
            OP_MD_TRANSFORM_VERTS_ONE8(omd, reqPtr, spr2);
            if (omd->nc == 0) {
                goto no_light; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
            {
                u32 f20 = flags & 0x20;
                if (f20 != 0) {
                    goto no_light; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
                }
            }
            {
                nbDst = nb;
                op_matrix_light4_vector(mtxBuf, EE_GET(struct Vec4 *, reqBuf->lightPositions), EE_GET(void *, reqBuf->localMatrix));
                OP_MD_LOAD_LIGHT_MATRICES(mtxBuf, reqBuf);
                {
                    s32 ncnt = omd->nc;
                    u8 *nsrc = EE_GET(void *, reqBuf->geometry.tables.normals);
                    if (ncnt > 0) {
                        vbOut = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
                        vb = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
                        primOfs = omd->pa;
                        blendVal = reqBuf->drawId;
                        do {
                            OP_MD_LIGHT_NORMAL_S16(nsrc, nbDst);
                            nbDst += 0x10;
                            nsrc += 6;
                            ncnt--;
                        } while (ncnt > 0);
                        goto gs_setup; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
                    }
                }
                goto reload_gs; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
        } else {
            if (reqBuf->secondMatrix == 0) {
                reqBuf->secondMatrix = reqBuf->matrix;
            }
            op_md_vertex_point4_s16(omd, reqBuf, spr);
            goto reload_gs; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
    no_light:
        vbOut = vb;
        primOfs = omd->pa;
        vb = nb;
        blendVal = reqBuf->drawId;
        goto gs_setup; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
    reload_gs:
        vbOut = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
        vb = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
        primOfs = omd->pa;
        blendVal = reqBuf->drawId;

    gs_setup:
        {
            GsEnvPacket *env0;
            GsEnvPacket *env1;
            u64 c20 = 0x20000000ULL;
            u64 g0 = 0x5000000000008001ULL;
            u64 e5 = 0xEEEEEULL;
            u64 c6 = 6ULL;

            vtxBuf = vbOut;
            normBuf = vb;
            prim = (OmdPrimH *)((u8 *)omd + primOfs);
            env0 = &g_GsEnvInitPacket;
            env1 = &g_OpMdGsEnvPacket;
            MODEL_DRAW(spr)->dma[0] = c20;
            MODEL_DRAW(spr)->gif[0] = g0;
            MODEL_DRAW(spr)->gif[1] = e5;
            MODEL_DRAW(spr)->tex0.reg = c6;
            MODEL_DRAW(spr)->dma[1] = 0ULL;

            if (blendVal != 0) {
                MODEL_DRAW(spr)->blend.alpha = MODEL_ALPHA(reqBuf);
                MODEL_DRAW(spr)->blend.fix = MODEL_ALPHA_FIX(reqBuf);
            } else {
                MODEL_DRAW(spr)->blend.alpha = omd->blend.bytes.alpha;
                MODEL_DRAW(spr)->blend.fix = omd->blend.bytes.alphafix;
            }
            MODEL_DRAW(spr)->blend.reg = 0x42ULL;
            MODEL_FULL(spr)->test = gsEnvQuad(&env1->test);
            if (reqBuf->flags & 8) {
                MODEL_FULL(spr)->zbuf = gsEnvQuad(&env1->zbuf);
            } else {
                MODEL_FULL(spr)->zbuf = gsEnvQuad(&env0->zbuf);
            }
            if (omd->flag & 4) {
                MODEL_FULL(spr)->clamp.data = 0ULL;
            } else {
                MODEL_FULL(spr)->clamp.data = 5ULL;
            }
            MODEL_FULL(spr)->clamp.reg = 8ULL;
            MODEL_RENDER(spr)->adTag.control = 0x1000000000008001ULL;
            MODEL_RENDER(spr)->adTag.registers = 0xEULL;
            OP_MD_LOAD_CLIP_BOUNDS(&g_OpClipBounds);
            MODEL_RENDER(spr)->orderingTable = EE_PUT(g_OpModelOrderingTable);
        }
    }

    OP_MD_INIT_ONE8_OT(spr2);

next_prim:
    switch (prim->ptype) {
    case OMD_G3:
    case OMD_G3L:
        MODEL_RENDER(spr)->primitiveTag.control = 0x6025C00000008001ULL;
        MODEL_RENDER(spr)->primitiveTag.registers = 0x414141ULL;
        count = prim->pc;
        g_OpDrawStats.submittedTriangles += count;
        if (prim->ptype == OMD_G3L) {
            prim++;
            goto prim_err; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
        prim++;
        OP_MD_DRAW_ONE8_TRI_UNTEX(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT3:
    case OMD_GT3L:
        MODEL_RENDER(spr)->primitiveTag.control = 0x902DC00000008001ULL;
        MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412ULL;
        MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        {
            u32 *texTab = g_OpTexSizeTable;
            u32 scrollU = opUvOffset(&reqBuf->uv.offset.u);
            u32 scrollV = opUvOffset(&reqBuf->uv.offset.v);
            OP_MD_OT_UV_SCROLL(spr2, texTab, scrollU, scrollV);
        }
        count = prim->pc;
        {
            OpDrawStats *st = &g_OpDrawStats;
            st->submittedTriangles += count;
        }
        if (prim->ptype == OMD_GT3L) {
            prim++;
            goto prim_err; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
        prim++;
        OP_MD_DRAW_ONE8_TRI_TEX(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_G4:
    case OMD_G4L:
        MODEL_RENDER(spr)->primitiveTag.control = 0x8026400000008001ULL;
        MODEL_RENDER(spr)->primitiveTag.registers = 0x41414141ULL;
        count = prim->pc;
        g_OpDrawStats.submittedQuads += count;
        if (prim->ptype == OMD_G4L) {
            prim++;
            goto prim_err; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
        prim++;
        OP_MD_DRAW_ONE8_QUAD_UNTEX(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT4:
    case OMD_GT4L:
        MODEL_RENDER(spr)->primitiveTag.control = 0xC02E400000008001ULL;
        MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412412ULL;
        MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        {
            u32 *texTab = g_OpTexSizeTable;
            u32 scrollU = opUvOffset(&reqBuf->uv.offset.u);
            u32 scrollV = opUvOffset(&reqBuf->uv.offset.v);
            OP_MD_OT_UV_SCROLL(spr2, texTab, scrollU, scrollV);
        }
        count = prim->pc;
        g_OpDrawStats.submittedQuads += count;
        if (prim->ptype == OMD_GT4L) {
            prim++;
            goto prim_err; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
        prim++;
        OP_MD_DRAW_ONE8_QUAD_TEX(prim, count, spr2, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    prim_err:
        DebugPrintf(g_OpMdOne8LightErrMsg);
        func_002EA328(1);
        break;

    default:
        break;
    }

    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    OP_MD_FLUSH_ONE8_OT(spr2);
    {
        s32 idx = g_OpScratchStackIdx;
        g_OpScratchStackIdx = idx - 1;
    }
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet) + 0x40;
}

u8 *op_md_one8_fog(OmdH *omd, OpMdDrawReq *reqArg)
{
    u32 stackPad[32]; /* DEBT(PADDING): preserve original 0x120 stack frame */
    u8 *reqPtr = (u8 *)reqArg;
    OmdPrimH *prim;
    u8 *vtxBuf;
    u8 *spr;
    OpMdDrawReq *reqBuf;
    u8 *fogBuf;
    s32 count;
    u8 *spr2;
    int spIdx;
    u8 *vbTmp;
    u8 *fbTmp;
    u64 e5;
    sptr tmp2;
    u64 reglist6;
    OpDrawStats *st3;

    (void)stackPad;

    if (op_md_packet_size_check(omd, EE_GET(u8 *, reqArg->packet), 1) != 0) {
        return EE_GET(u8 *, reqArg->packet);
    }

    spIdx = g_OpScratchStackIdx;
    {
        EE_PTR(u8) *spTab = g_OpScratchStack.cursor;
        spr = EE_GET(u8 *, spTab[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        st3 = (OpDrawStats *)(spr + 0x2800);
        spr2 = spr;
        reqBuf = &MODEL_RENDER(spr)->state.request;
        spTab[spIdx] = EE_PUT((u8 *)st3);
    }

    OP_MD_COPY_REQUEST(reqBuf, reqPtr, 0);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.uv, reqPtr + 0x10, 1);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.matrix, reqPtr + 0x20, 2);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.viewMatrix, reqPtr + 0x30, 3);
    {
        u8 *src4 = reqPtr + 0x40;
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.x40, src4, 4);
    }
    reqPtr = (u8 *)reqBuf;
    MMI_SQ_ZERO(0x1E0, spr2);
    {
        uptr mask = EE_ADDRESS_MASK & ~(uptr)0x3F;
        void *points = EE_GET(struct T6_LtPt *, reqBuf->geometry.tables.points);
        tmp2 = (sptr)EE_GET(u8 *, reqBuf->packet);
        tmp2 = ((uptr)tmp2 + 0x3F) & mask;
        reqBuf->packet = EE_PUT((u8 *)tmp2);
        OP_MD_RESOLVE_GEOMETRY(reqBuf, omd, points);
    }

    OP_MD_SETUP_COLOR_SPECULAR(reqBuf, spr2);

    {
        u8 *vb = EE_GET(void *, reqBuf->workBuffer);
        u8 *fogTab = g_OpFogParam;
        s32 vc;
        u8 *fb;
        MODEL_RENDER(spr)->vertices = EE_PUT(vb);
        vc = omd->vc;
        fb = vb + (vc << 4);
        MODEL_RENDER(spr)->fog = EE_PUT(fb);
        vbTmp = vb;
        OP_MD_TRANSFORM_VERTS_S16_FOG(omd, reqPtr, spr2, fogTab);
        fbTmp = fb;
    }

    {
        GsEnvPacket *env0;
        GsEnvPacket *env1;

        {
            u64 c20;
            u64 g0;
            u64 c6;
            env0 = &g_GsEnvInitPacket;
            e5 = 0xEEEEEULL;
            c20 = 0x20000000ULL;
            MODEL_DRAW(spr)->gif[1] = e5;
            env1 = &g_OpMdGsEnvPacket;
            g0 = 0x5000000000008001ULL;
            c6 = 6ULL;
            MODEL_DRAW(spr)->dma[0] = c20;
            MODEL_DRAW(spr)->gif[0] = g0;
            vtxBuf = vbTmp;
            MODEL_DRAW(spr)->tex0.reg = c6;
            fogBuf = fbTmp;
            MODEL_DRAW(spr)->dma[1] = 0ULL;
        }
        tmp2 = omd->pa;
        prim = (OmdPrimH *)((u8 *)omd + tmp2);

        if ((s16)reqBuf->drawId != 0) {
            MODEL_DRAW(spr)->blend.alpha = MODEL_ALPHA(reqBuf);
            MODEL_DRAW(spr)->blend.fix = MODEL_ALPHA_FIX(reqBuf);
        } else {
            MODEL_DRAW(spr)->blend.alpha = omd->blend.bytes.alpha;
            MODEL_DRAW(spr)->blend.fix = omd->blend.bytes.alphafix;
        }
        MODEL_DRAW(spr)->blend.reg = 0x42ULL;
        MODEL_FULL(spr)->test = gsEnvQuad(&env1->test);
        if (reqBuf->flags & 8) {
            MODEL_FULL(spr)->zbuf = gsEnvQuad(&env1->zbuf);
        } else {
            MODEL_FULL(spr)->zbuf = gsEnvQuad(&env0->zbuf);
        }
        if (omd->flag & 4) {
            MODEL_FULL(spr)->clamp.data = 0ULL;
        } else {
            MODEL_FULL(spr)->clamp.data = 5ULL;
        }
        MODEL_FULL(spr)->clamp.reg = 8ULL;
        MODEL_RENDER(spr)->adTag.control = 0x1000000000008001ULL;
        MODEL_RENDER(spr)->adTag.registers = 0xEULL;
    }

    OP_MD_LOAD_CLIP_BOUNDS(&g_OpClipBounds);
    MODEL_RENDER(spr)->orderingTable = EE_PUT(g_OpModelOrderingTable);
    OP_MD_INIT_ONE8_OT(spr2);

next_prim:
    switch (prim->ptype) {
    case OMD_G3:
        {
            u64 tag0 = 0x6035C00000008001ULL;
            u64 reglist = 0x414141ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0;
            st3 = &g_OpDrawStats;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist;
            count = prim->pc;
            prim++;
            tmp2 = st3->submittedTriangles;
            st3->submittedTriangles = tmp2 + count;
        }
        OP_MD_DRAW_ONE8_FOG_TRI_UNTEX(prim, count, spr2, vtxBuf, fogBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT3:
        {
            u64 tag0 = 0x903DC00000008001ULL;
            reglist6 = 0x412412412ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist6;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_RENDER(spr)->primitiveTag.control = tag0;
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        }
        {
            u32 *texTab = g_OpTexSizeTable;
            u32 scrollU = opUvOffset(&reqBuf->uv.offset.u);
            u32 scrollV = opUvOffset(&reqBuf->uv.offset.v);
            OP_MD_OT_UV_SCROLL(spr2, texTab, scrollU, scrollV);
        }
        count = prim->pc;
        {
            OpDrawStats *st = &g_OpDrawStats;
            tmp2 = st->submittedTriangles;
            prim++;
            st->submittedTriangles = tmp2 + count;
        }
        OP_MD_DRAW_ONE8_FOG_TRI_TEX(prim, count, spr2, vtxBuf, fogBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_G4:
        MODEL_RENDER(spr)->primitiveTag.control = 0x8036400000008001ULL;
        MODEL_RENDER(spr)->primitiveTag.registers = 0x41414141ULL;
        count = prim->pc;
        {
            s32 c = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = c + count;
        }
        OP_MD_DRAW_ONE8_FOG_QUAD_UNTEX(prim, count, spr2, vtxBuf, fogBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT4:
        {
            u64 tag0 = 0xC03E400000008001ULL;
            reglist6 = 0x412412412412ULL;
            MODEL_RENDER(spr)->primitiveTag.registers = reglist6;
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_RENDER(spr)->primitiveTag.control = tag0;
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        }
        {
            u32 *texTab;
            u32 scrollU;
            u32 scrollV;
            s32 c;
            texTab = g_OpTexSizeTable;
            scrollU = opUvOffset(&reqBuf->uv.offset.u);
            scrollV = opUvOffset(&reqBuf->uv.offset.v);
            OP_MD_OT_UV_SCROLL(spr2, texTab, scrollU, scrollV);
            count = prim->pc;
            c = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = c + count;
        }
        OP_MD_DRAW_ONE8_FOG_QUAD_TEX(prim, count, spr2, vtxBuf, fogBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_G3L:
    case OMD_GT3L:
    case OMD_G4L:
    case OMD_GT4L:
        DebugPrintf(g_OpMdOnefLightErrMsg);
        func_002EA328(1);
        break;

    default:
        break;
    }

    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    OP_MD_FLUSH_ONE8_OT(spr2);
    {
        s32 idx = g_OpScratchStackIdx;
        g_OpScratchStackIdx = idx - 1;
    }
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet) + 0x40;
}

u8 *op_md_chara_path3(OmdH *omd, OpMdDrawReq *reqArg)
{
    u32 stackPad[8]; /* DEBT(PADDING): preserve original 0xC0 stack frame */
    u8 *reqPtr = (u8 *)reqArg;
    s32 count;
    u8 *spr;
    u8 *spr2;
    OpMdDrawReq *reqBuf;
    u8 *normBuf;
    OmdPrimH *prim;
    u8 *vtxBuf;
    int spIdx;
    u32 fogVal;
    uptr r2;
    uptr r3;
    void *r5;

    (void)stackPad;
    spIdx = g_OpScratchStackIdx;
    {
        r5 = g_OpScratchStack.cursor;
        spr = EE_GET(u8 *, ((EePtr *)r5)[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        r3 = (uptr)(spr + 0x1800);
        spr2 = spr;
        reqBuf = &MODEL_RENDER(spr)->state.request;
        ((EePtr *)r5)[spIdx] = EE_PUT((u8 *)r3);
    }

    OP_MD_COPY_REQUEST(reqBuf, reqPtr, 0);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.uv, reqPtr + 0x10, 1);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.matrix, reqPtr + 0x20, 2);
    OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.viewMatrix, reqPtr + 0x30, 3);
    {
        r5 = reqPtr + 0x40;
        OP_MD_COPY_REQUEST(&MODEL_RENDER(spr)->state.request.x40, (u8 *)r5, 4);
    }
    reqPtr = (u8 *)reqBuf;

    MMI_SQ_ZERO(0x1E0, spr2);
    {
        void *vp;
        void *np;
        r2 = (uptr)EE_GET(struct T6_LtPt *, reqBuf->geometry.tables.points);
        vp = (void *)r2;
        if (r2 == 0) {
            s32 vofs = omd->va;
            vp = (u8 *)omd + vofs;
        }
        np = EE_GET(void *, reqBuf->geometry.tables.normals);
        if (np == 0) {
            np = (u8 *)omd + omd->na;
        }
        reqBuf->geometry.tables.points = EE_PUT(vp);
        reqBuf->geometry.tables.normals = EE_PUT(np);
    }

    {
        u32 col = reqBuf->color.packed;
        OP_MD_UNPACK_COLOR(col);
    }
    OP_MD_STORE_COLOR(spr2);
    fogVal = op_ffxambient_to_omdambient();
    {
        u32 fog = fogVal;
        u32 *specPtr = &reqBuf->specular;
        u32 alpha = reqBuf->baseLevel;
        OP_MD_INIT_FOG_SPECULAR(specPtr, alpha, fog, spr2);
    }

    {
        s32 vertCnt = omd->vc;
        u8 *vb = EE_GET(void *, reqBuf->workBuffer);
        MODEL_RENDER(spr)->vertices = EE_PUT(vb);
        MODEL_RENDER(spr)->normals = EE_PUT(vb + (vertCnt << 5));
    }

    {
        u32 rflags = reqBuf->flags;
        if (!(rflags & 0x40)) {
            OP_MD_TRANSFORM_VERTS(omd, reqPtr, spr2);
            {
                s32 normCnt = omd->nc;
                if (normCnt != 0 && !(r2 = rflags & 0x20)) {
                    op_md_normal_light4_plus_ffx(omd, reqBuf, spr);
                }
            }
        } else {
            op_md_vertex_point4_plus_ffx_fog(omd, reqBuf, spr);
        }
    }

    {
        GsEnvPacket *env0 = &g_GsEnvInitPacket;
        GsEnvPacket *env1 = &g_OpMdGsEnvPacket;

        MODEL_DRAW(spr)->dma[0] = 0x70000005ULL;
        MODEL_DRAW(spr)->dma[1] = 0ULL;
        MODEL_DRAW(spr)->gif[0] = 0x4000000000008001ULL;
        MODEL_DRAW(spr)->gif[1] = 0xEEEEEEEEULL;
        MODEL_DRAW(spr)->tex0.reg = 6ULL;

        prim = (OmdPrimH *)((u8 *)omd + omd->pa);
        vtxBuf = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
        normBuf = EE_GET(u8 *, MODEL_RENDER(spr)->normals);

        if ((s16)reqBuf->drawId != 0) {
            MODEL_DRAW(spr)->blend.alpha = MODEL_ALPHA(reqBuf);
            MODEL_DRAW(spr)->blend.fix = MODEL_ALPHA_FIX(reqBuf);
        } else {
            MODEL_DRAW(spr)->blend.alpha = omd->blend.bytes.alpha;
            MODEL_DRAW(spr)->blend.fix = omd->blend.bytes.alphafix;
        }
        MODEL_DRAW(spr)->blend.reg = 0x42ULL;
        if (reqBuf->flags & 8) {
            MODEL_COMPACT(spr)->zbuf = gsEnvQuad(&env1->zbuf);
        } else {
            MODEL_COMPACT(spr)->zbuf = gsEnvQuad(&env0->zbuf);
        }
        if (omd->flag & 4) {
            MODEL_COMPACT(spr)->clamp.data = 0ULL;
        } else {
            MODEL_COMPACT(spr)->clamp.data = 5ULL;
        }
        MODEL_COMPACT(spr)->clamp.reg = 8ULL;
    }

    OP_MD_LOAD_CLIP_BOUNDS(&g_OpClipBounds);

next_prim:
    {
        s8 ptype = prim->ptype;
        if (ptype < 0) {
            goto done_prims; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
        if (ptype >= 2) {
            if (ptype == MDC_TRIANGLE_GROUP) {
                goto case_10; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
            }
            goto done_prims; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
        }
        MODEL_RENDER(spr)->primitiveTag.control = 0x6005C00000008001ULL;
        MODEL_RENDER(spr)->primitiveTag.registers = 0x414141ULL;
        DebugPrintf(g_OpMdCharaPath3Fmt, prim);
        func_002EA328(1);

    case_10:
        MODEL_RENDER(spr)->primitiveTag.control = 0x903DC00000008001ULL;
        {
            u32 t0 = opTextureBase(&reqBuf->textureOffsets.base.texture);
            MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + t0;
            MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412ULL;
            r3 = opTextureBase(&reqBuf->textureOffsets.base.palette);
            MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (r3 << 5);
        }
        OP_MD_UNPACK_PRIM_COLOR(prim, spr2);
        OP_MD_UV_SCROLL_AND_KICK_STATE(reqBuf, spr2);
        count = prim->pc;
        {
            OpDrawStats *stats = &g_OpDrawStats;
            stats->submittedTriangles += count;
        }
        prim += sizeof(OmdExtendedGroup) / sizeof(*prim);
        if (reqBuf->flags & 0x20) {
            OP_MD_DRAW_TRI_UNLIT(prim, count, spr2, vtxBuf);
        } else {
            OP_MD_DRAW_TRI_LIT(prim, count, spr2, vtxBuf, normBuf);
        }
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */
    }
done_prims:

    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    OP_MD_WAIT_GIF_DMA();
    r2 = g_OpScratchStackIdx;
    g_OpScratchStackIdx = r2 - 1;
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet);
}

void op_md_ref_nolight(OmdH *omd, OpMdDrawReq *reqBuf, const Oef2Texture *envTex, float param)
{
    s32 count;
    u8 *spr;
    u8 *normBuf;
    OmdPrimH *prim;
    u8 *vtxBuf;
    u8 *envBuf;
    s64 tex0;
    u32 *texTab;
    u32 scrollV;

    spr = (u8 *)op_spr_alloc(0x1800);
    omd->flag |= 4;
    reqBuf = op_md_spr_init(omd, reqBuf, spr);

    {
        tex0 = (s32)reqBuf->color.packed;
        OP_MD_UNPACK_COLOR(tex0);
    }
    OP_MD_STORE_COLOR(spr);
    {
        u32 *specPtr = &reqBuf->specular;
        OP_MD_UNPACK_SPECULAR(specPtr, spr);
    }

    {
        s32 normCnt = omd->nc;
        envBuf = EE_GET(u8 *, MODEL_RENDER(spr)->normals) + (normCnt << 4);
        *(u8 **)(spr + 0x400) = envBuf;
    }

    OP_MD_TRANSFORM_VERTS_DUAL(omd, reqBuf, spr);
    op_md_ref_uv_make(omd, reqBuf, spr, envBuf, (int)param, envTex->bufferWidth << 4, envTex->b0B << 4);

    {
        OmdPrimH *p = (OmdPrimH *)((u8 *)omd + omd->pa);
        vtxBuf = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
        normBuf = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
        prim = p;
    }
    OP_MD_LOAD_CLIP_BOUNDS(&g_OpClipBounds);

next_prim:
    switch (prim->ptype) {
    case OMD_GT3L:
        MODEL_RENDER(spr)->primitiveTag.control = 0x902DC00000008001ULL;
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412ULL;
        tex0 = envTex->header.tex0;
        texTab = g_OpTexSizeTable;
        count = opUvOffset(&reqBuf->uv.offset.u);
        scrollV = opUvOffset(&reqBuf->uv.offset.v);
        ((ModelPackedTex *)spr)->tex0.data = tex0;
        OP_MD_ENV_UV_SCROLL_AND_KICK(spr, texTab, count, scrollV);
        count = prim->pc;
        OP_MD_ADD_STAT_S8(submittedTriangles, count);
        prim++;
        OP_MD_DRAW_ENV_TRI_VCOL(prim, count, spr, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT4L:
        MODEL_RENDER(spr)->primitiveTag.control = 0xC02E400000008001ULL;
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412412ULL;
        tex0 = envTex->header.tex0;
        texTab = g_OpTexSizeTable;
        count = opUvOffset(&reqBuf->uv.offset.u);
        scrollV = opUvOffset(&reqBuf->uv.offset.v);
        ((ModelPackedTex *)spr)->tex0.data = tex0;
        OP_MD_ENV_UV_SCROLL_AND_KICK(spr, texTab, count, scrollV);
        count = prim->pc;
        {
            s32 c = g_OpDrawStats.submittedQuads;
            g_OpDrawStats.submittedQuads = c + count;
        }
        prim++;
        OP_MD_DRAW_ENV_QUAD_VCOL(prim, count, spr, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case 0x10:
        MODEL_RENDER(spr)->primitiveTag.control = 0x902DC00000008001ULL;
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412ULL;
        tex0 = envTex->header.tex0;
        texTab = g_OpTexSizeTable;
        count = opUvOffset(&reqBuf->uv.offset.u);
        scrollV = opUvOffset(&reqBuf->uv.offset.v);
        ((ModelPackedTex *)spr)->tex0.data = tex0;
        OP_MD_ENV_UV_SCROLL_AND_KICK(spr, texTab, count, scrollV);
        count = prim->pc;
        OP_MD_ADD_STAT_S8(submittedTriangles, count);
        prim += sizeof(OmdExtendedGroup) / sizeof(*prim);
        OP_MD_DRAW_ENV_TRI_FLAT(prim, count, spr, vtxBuf, normBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    default:
        break;
    }

    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    OP_MD_WAIT_GIF_DMA();
    op_spr_free(0x1800);
}

typedef struct {
    u32 low, high;
    u64 reg;
} ModelGsWrite;

typedef struct {
    u8 reserved[0x400];
    struct {
        u64 dma[2], gif[2];
        ModelGsWrite test, frame, zbuf;
    } setup;
    u8 pad450[0x30];
    struct {
        u64 dma[2], gif[2];
        u_long128 test, frame, zbuf;
    } restore;
} ModelGsScratch;

/* DEBT(CAST): a separate local pointer changes scheduling of the DMA setup. */
#define MODEL_GS(spr) ((ModelGsScratch *)(spr))

u8 *op_md_draw_zbuf(OmdH *omdArg, OpMdDrawReq *reqArg, s32 zValArg, u32 alphaRegArg)
{
    OmdH *omd;
    s32 zVal;
    u32 alphaReg;
    sptr count;
    u8 *spr2;
    u8 *spr;
    OpMdDrawReq *reqBuf;
    u8 *normBuf;
    OmdPrimH *prim;
    u8 *vtxBuf;
    u16 vertCnt;
    int spIdx;
    sptr tmp3;

    HOST_ONLY(reqBuf = reqArg; alphaReg = alphaRegArg; zVal = zValArg; omd = omdArg;)
    (reqBuf = reqArg, alphaReg = alphaRegArg, zVal = zValArg, omd = omdArg);

    reqBuf->flags |= 8;
    spIdx = g_OpScratchStackIdx;
    {
        EE_PTR(u8) *spTab = g_OpScratchStack.cursor;
        spr = EE_GET(u8 *, spTab[spIdx]);
        spIdx++;
        g_OpScratchStackIdx = spIdx;
        spr2 = spr;
        spTab[spIdx] = EE_PUT(spr + 0x1800);
    }
    reqBuf = op_md_spr_init(omd, reqBuf, spr);
    MMI_SQ_ZERO(0x1E0, spr2);

    OP_MD_SETUP_COLOR_SPECULAR(reqBuf, spr2);

    {
        u8 *vb = EE_GET(void *, reqBuf->workBuffer);
        tmp3 = omd->vc;
        vertCnt = (u16)omd->vc;
        MODEL_RENDER(spr)->vertices = EE_PUT(vb);
        MODEL_RENDER(spr)->normals = EE_PUT(vb + (tmp3 << 4));
    }

    if ((reqBuf->flags | omd->flag) & 0x400) {
        OP_MD_TRANSFORM_VERTS_DUAL(omd, reqBuf, spr2);
    } else {
        OP_MD_TRANSFORM_VERTS_S16_DUAL(omd, reqBuf, spr2);
    }

    {
        float zf = (float)zVal;
        s32 n16;
        u8 *vp;
        s32 w2;
        n16 = (s32)vertCnt << 16;
        vp = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
        if (n16 > 0) {
            count = 0;
            do {
                *(float *)(vp + 8) = zf;
                count++;
                w2 = n16 >> 16;
                vp += 0x10;
                if (count >= w2) {
                    break;
                }
            } while (1);
        }
        {
            u64 dmaTag = 0x70000004ULL;
            u64 gifTag0 = 0x3000000000008001ULL;
            u64 gifTag1 = 0xEEEEEEEEULL;
            u_long128 q60;
            u64 d68;
            u64 d28;
            u_long128 q20;

            MODEL_GS(spr)->setup.dma[0] = dmaTag;
            MODEL_GS(spr)->setup.dma[1] = 0ULL;
            tmp3 = (sptr)&g_GsEnvInitPacket;
            MODEL_GS(spr)->setup.gif[0] = gifTag0;
            w2 = 0x30000;
            MODEL_GS(spr)->setup.gif[1] = gifTag1;
            w2 |= 0xD;
            q60 = *(u_long128 *)((u8 *)tmp3 + offsetof(GsEnvPacket, test));
            d68 = *(u64 *)((u8 *)tmp3 + offsetof(GsEnvPacket, test.ad.reg));
            MODEL_GS(spr)->setup.test.low = w2;
            MODEL_GS(spr)->setup.test.reg = d68;
            MODEL_GS(spr)->restore.test = q60;

            d28 = *(u64 *)((u8 *)tmp3 + offsetof(GsEnvPacket, frame.ad.reg));
            w2 = *(u32 *)((u8 *)tmp3 + offsetof(GsEnvPacket, frame));
            q20 = *(u_long128 *)((u8 *)tmp3 + offsetof(GsEnvPacket, frame));
            MODEL_GS(spr)->setup.frame.low = w2;
            MODEL_GS(spr)->setup.frame.high = alphaReg;
            MODEL_GS(spr)->setup.frame.reg = d28;
            MODEL_GS(spr)->restore.frame = q20;

            MODEL_GS(spr)->setup.zbuf.low = *(u32 *)((u8 *)tmp3 + offsetof(GsEnvPacket, zbuf));
            MODEL_GS(spr)->setup.zbuf.high = 0;
            MODEL_GS(spr)->setup.zbuf.reg = *(u64 *)((u8 *)tmp3 + offsetof(GsEnvPacket, zbuf.ad.reg));
            MODEL_GS(spr)->restore.dma[0] = dmaTag;
            MODEL_GS(spr)->restore.dma[1] = 0ULL;
            MODEL_GS(spr)->restore.gif[0] = gifTag0;
            MODEL_GS(spr)->restore.gif[1] = gifTag1;
            MODEL_GS(spr)->restore.zbuf = *(u_long128 *)((u8 *)tmp3 + offsetof(GsEnvPacket, zbuf));
        }
    }

    op_gif_dma_wait();
    sceDmaSend(g_OpDmaGif, DMA_SCRATCHPAD_CHAIN(&((ModelGsScratch *)spr)->setup));

    prim = (OmdPrimH *)((u8 *)omd + omd->pa);
    vtxBuf = EE_GET(u8 *, MODEL_RENDER(spr)->vertices);
    normBuf = EE_GET(u8 *, MODEL_RENDER(spr)->normals);
    OP_MD_LOAD_CLIP_BOUNDS(&g_OpClipBounds);

    {
        u32 r7;
        s64 r8;

next_prim:
    switch (prim->ptype) {
    case OMD_G3:
        {
            u64 tag0 = 0x6025C00000008001ULL;
            r8 = 0x414141ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0;
            MODEL_RENDER(spr)->primitiveTag.registers = r8;
        }
        OP_MD_KICK_STATE(spr2);
        count = prim->pc;
        OP_MD_ADD_STAT_S8(submittedTriangles, count);
        prim++;
        OP_MD_DRAW_SHADOW_TRI_UNTEX(prim, count, spr2, vtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT3:
        MODEL_RENDER(spr)->primitiveTag.control = 0x902DC00000008001ULL;
        MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412ULL;
        MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        count = (sptr)g_OpTexSizeTable;
        OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, (u32 *)count, reqBuf);
        count = prim->pc;
        OP_MD_ADD_STAT_S8(submittedTriangles, count);
        prim++;
        OP_MD_DRAW_SHADOW_TRI_TEX(prim, count, spr2, vtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_G4:
        {
            u64 tag0 = 0x8026400000008001ULL;
            r8 = 0x41414141ULL;
            MODEL_RENDER(spr)->primitiveTag.control = tag0;
            MODEL_RENDER(spr)->primitiveTag.registers = r8;
        }
        OP_MD_KICK_STATE(spr2);
        count = prim->pc;
        {
            s32 c = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = c + count;
        }
        OP_MD_DRAW_SHADOW_QUAD_UNTEX(prim, count, spr2, vtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_GT4:
        MODEL_RENDER(spr)->primitiveTag.control = 0xC02E400000008001ULL;
        MODEL_DRAW(spr)->tex0.words[0] = MODEL_TEX0_WORDS(prim)[0] + opTextureBase(&reqBuf->textureOffsets.base.texture);
        MODEL_RENDER(spr)->primitiveTag.registers = 0x412412412412ULL;
        MODEL_DRAW(spr)->tex0.words[1] = MODEL_TEX0_WORDS(prim)[1] + (opTextureBase(&reqBuf->textureOffsets.base.palette) << 5);
        count = (sptr)g_OpTexSizeTable;
        OP_MD_ENV_UV_SCROLL_KICK_FROM_REQ(spr2, (u32 *)count, reqBuf);
        count = prim->pc;
        {
            s32 c = g_OpDrawStats.submittedQuads;
            prim++;
            g_OpDrawStats.submittedQuads = c + count;
        }
        OP_MD_DRAW_SHADOW_QUAD_TEX(prim, count, spr2, vtxBuf);
        goto next_prim; /* DEBT(GOTO): for(;;)+switch dispatch likely original */

    case OMD_G3L:
    case OMD_GT3L:
    case OMD_G4L:
    case OMD_GT4L:
        DebugPrintf(g_OpMdDrawZbufLightErrMsg);
        func_002EA328(1);
        break;

    default:
        break;
    }
    }

    g_OpDrawStats.drawnTriangles += MODEL_RENDER(spr)->triangles;
    g_OpDrawStats.drawnQuads += MODEL_RENDER(spr)->quads;
    op_gif_dma_wait();
    sceDmaSend(g_OpDmaGif, DMA_SCRATCHPAD_CHAIN(&((ModelGsScratch *)spr)->restore));
    op_gif_dma_wait();
    tmp3 = g_OpScratchStackIdx;
    g_OpScratchStackIdx = tmp3 - 1;
    return EE_GET(u8 *, MODEL_RENDER(spr)->state.request.packet);
}

#include "op_shape_vu0.h"

extern u8 g_OpOtBucketMain[];

typedef struct {
    u64 control;
    u64 registers;
} ShapeGifTag;

/* The standard chain sets CLAMP before the primitives. With TEST or ZBUF
 * overrides the setup grows by two A+D entries and a restore follows the draw. */
typedef struct {
    s64 dma;
    u64 reserved;
    ShapeGifTag setup;
    u64 clamp[2]; /* Only the low half of this packed GIF register is written. */
    union {
        ShapeGifTag draw;
        struct {
            GsAdPacket test;
            GsAdPacket zbuf;
            ShapeGifTag draw;
        } override;
    } body;
} ShapeChainHeader;

typedef struct {
    ShapeGifTag setup;
    u_long128 test;
    u_long128 zbuf;
} ShapeRestore;

void *op_shape_draw(OpShapePacket *shapeArg, ShapeDrawParams *draw)
{
    u32 stackPad[8]; /* DEBT(PADDING): preserve original 0x80 stack frame */
    u8 *pkt;
    OpShapePacket *shape = shapeArg;
    ShapeChainHeader *hdr;
    u16 flags;
    u16 shapeFlags;
    s16 *verts;
    u8 *attrs;
    u32 drawn;
    u32 primFog;
    s32 qwc;
    s32 otIdx;

    (void)stackPad;
    flags = draw->flags;
    if (!(flags & 4)) {
        uptr p = (uptr)EE_GET(void *, draw->packet) + 0xF;
        uptr mask = ~(uptr)0xF;
        pkt = (u8 *)(p & mask);
    } else {
        pkt = (u8 *)op_spr_alloc(0x1800);
        flags = draw->flags;
    }

    {
        OpDrawStats *st = &g_OpDrawStats;
        s32 cnt0 = shape->count;
        s32 attrOfs;
        s32 prevCnt;
        s32 nextCnt;
        ModelClipData *clipTab;
        attrOfs = shape->attrOffset;
        prevCnt = st->submittedShapes;
        attrs = (u8 *)shape + attrOfs;
        clipTab = &g_OpClipBounds;
        nextCnt = prevCnt + cnt0;
        hdr = (ShapeChainHeader *)pkt;
        st->submittedShapes = nextCnt;
        verts = shape->vertices;
        OP_VU0_LOAD_CLIP_BOUNDS(clipTab);
    }

    pkt += offsetof(ShapeChainHeader, body.draw) + sizeof(ShapeGifTag);
    shapeFlags = shape->flags;
    {
        u32 hasEnv = flags & 0x18;
        u8 *pktExt = pkt + 2 * sizeof(GsAdPacket);
        if (hasEnv) {
            pkt = pktExt;
        }
    }

    if (!(shapeFlags & 8)) {
        if (!(flags & 0xC00)) {
            if (draw->secondMatrix == 0) {
                OP_SHAPE_TRANSFORM_SPRITE(shape, draw, verts, attrs, pkt, drawn);
            } else {
                OP_SHAPE_TRANSFORM_SPRITE_DUAL(shape, draw, verts, attrs, pkt, drawn);
            }
        } else {
            OP_SHAPE_TRANSFORM_SPRITE_FOG(shape, draw, verts, attrs, pkt, drawn);
        }
    } else {
        if (!(flags & 0xC00)) {
            if (draw->secondMatrix == 0) {
                OP_SHAPE_TRANSFORM_QUAD(shape, draw, verts, attrs, pkt, drawn);
            } else {
                OP_SHAPE_TRANSFORM_QUAD_DUAL(shape, draw, verts, attrs, pkt, drawn);
            }
        } else {
            OP_SHAPE_TRANSFORM_QUAD_FOG(shape, draw, verts, attrs, pkt, drawn);
        }
    }

    {
        u32 cnt = drawn;
        s32 total = g_OpDrawStats.drawnShapes + cnt;
        g_OpDrawStats.drawnShapes = total;
        primFog = (flags & 0x800) ? 0x20 : 0;
        if (cnt != 0) {
            if (flags & 0x18) {
                GsEnvPacket *env = &g_GsEnvInitPacket;
                ShapeRestore *restore = (ShapeRestore *)pkt;

                hdr->setup.control = 0x3000000000000001ULL;
                hdr->setup.registers = 0xEE8ULL;
                hdr->clamp[0] = 5ULL;
                hdr->body.override.test.reg = 0x47ULL;
                if (flags & 0x10) {
                    hdr->body.override.test.data = 0x3000DULL;
                } else {
                    hdr->body.override.test.data = env->test.ad.data;
                }
                hdr->body.override.zbuf.reg = 0x4EULL;
                if (flags & 8) {
                    hdr->body.override.zbuf.data = env->zbuf.ad.data & 0xFFFFFFFEFFFFFFFFULL;
                } else {
                    hdr->body.override.zbuf.data = env->zbuf.ad.data;
                }

                if (shapeFlags & 8) {
                    u64 lo = (u64)(u16)cnt | 0xE000000000000000ULL;
                    u64 hi = ((u64)(primFog | 0x54) << 47) | 0x0000400000000000ULL;
                    hdr->body.override.draw.registers = 0x00412412412412E6ULL;
                    hdr->body.override.draw.control = lo | hi;
                } else {
                    u64 lo = (u64)(u16)cnt | 0x7000000000000000ULL;
                    u64 hi = ((u64)(primFog | 0x56) << 47) | 0x0000400000000000ULL;
                    hdr->body.override.draw.registers = 0x042412E6ULL;
                    hdr->body.override.draw.control = lo | hi;
                }

                restore->setup.control = 0x2000000000008001ULL;
                restore->test = gsEnvQuad(&env->test);
                restore->setup.registers = 0xEEULL;
                restore->zbuf = gsEnvQuad(&env->zbuf);
                pkt += sizeof(ShapeRestore);
            } else {
                hdr->setup.control = 0x1000000000000001ULL;
                hdr->setup.registers = 8ULL;
                hdr->clamp[0] = 5ULL;
                if (shapeFlags & 8) {
                    u64 lo = (((u64)cnt | 0x8000ULL) & 0xFFFFULL) | 0xE000000000000000ULL;
                    u64 hi = ((u64)(primFog | 0x54) << 47) | 0x0000400000000000ULL;
                    hdr->body.draw.control = lo | hi;
                    hdr->body.draw.registers = 0x00412412412412E6ULL;
                } else {
                    u64 lo = (((u64)cnt | 0x8000ULL) & 0xFFFFULL) | 0x7000000000000000ULL;
                    u64 hi = ((u64)(primFog | 0x56) << 47) | 0x0000400000000000ULL;
                    hdr->body.draw.control = lo | hi;
                    hdr->body.draw.registers = 0x042412E6ULL;
                }
            }

            qwc = (s32)(pkt - (u8 *)hdr) / 16;
            if (flags & 4) {
                hdr->dma = qwc + 0x6FFFFFFF;
                EE_PROTO(int (*)(void), op_gif_dma_wait)();
                sceDmaSend(g_OpDmaGif, DMA_SCRATCHPAD_CHAIN(hdr));
                op_gif_dma_wait();
                op_spr_free(0x1800);
                return EE_GET(void *, draw->packet);
            }

            if (flags & 0x20) {
                otIdx = draw->params.otIndex;
                if (otIdx < 0) {
                    otIdx = 0;
                } else if (otIdx >= 0x103C) {
                    otIdx = 0x103B;
                }
                OP_OT_LINK_PACKET(g_OpOtBucketMain, hdr, otIdx, qwc);
                return pkt;
            } else {
                otIdx = *(s32 *)(pkt - 8) / 0x3000;
                if (otIdx < 0) {
                    otIdx = 0;
                } else if (otIdx >= 0x1000) {
                    otIdx = 0xFFF;
                }
                OP_OT_LINK_PACKET(g_OpModelOrderingTable, hdr, otIdx, qwc);
                return pkt;
            }
        } else {
            if (flags & 4) {
                op_spr_free(0x1800);
            }
            return pkt;
        }
    }
}
