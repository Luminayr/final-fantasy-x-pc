/* The renderer "hw": native cross-platform hardware GPU renderer via SDL3 GPU
 * (Metal on macOS Apple Silicon, Vulkan on Linux arm64/x86-64, D3D12/Vulkan on Windows x86-64).
 *
 * Uses true hardware triangle rasterization, hardware D32_FLOAT depth buffering, hardware
 * alpha blending, hardware bilinear + anisotropic texture samplers, and direct SDL_GPUTexture
 * render targets, feeding directly into the shared post-processing and presentation pipeline. */
#include "sdl.h"
#include "../graphics/gs.h"
#include "../graphics/texture.h"
#include "../graphics/scene3d.h"
#include "../graphics/rt_backend.h"
#include "../graphics/shaders/generated/hw_vert.hlsl.h"
#include "../graphics/shaders/generated/hw_vert.msl.h"
#include "../graphics/shaders/generated/hw_vert.spv.h"
#include "../graphics/shaders/generated/hw_frag.hlsl.h"
#include "../graphics/shaders/generated/hw_frag.msl.h"
#include "../graphics/shaders/generated/hw_frag.spv.h"
#include "../graphics/shaders/generated/rt_comp_v.hlsl.h"
#include "../graphics/shaders/generated/rt_comp_v.msl.h"
#include "../graphics/shaders/generated/rt_comp_v.spv.h"
#include "../graphics/shaders/generated/rt_comp_f.hlsl.h"
#include "../graphics/shaders/generated/rt_comp_f.msl.h"
#include "../graphics/shaders/generated/rt_comp_f.spv.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- vertex and draw call structures ---- */

typedef struct HwVertex {
    float x, y, z, q;       /* screen-space pixels, z in [0,1], perspective Q (1.0 for fixed UV) */
    float u, v, fog, pad;   /* texel coords * q, fog in [0,1] */
    u32 rgba;               /* packed R8G8B8A8 (PS2 0..255) */
} HwVertex;

typedef struct HwDrawCall {
    u32 firstVert, vertCount;
    u32 fbp, fbw, fpsm, zbp, zpsm;
    int scX0, scY0, scX1, scY1;
    u32 pipeKey;
    u32 gsFlags;
    u32 fragFlagsY;         /* tfx | (ate<<2) | (atst<<3) | (afail<<6) | (aref<<8) | (alphaMode<<16) */
    u32 fragFlagsZ;         /* wms | (wmt<<2) | (isRT<<4) */
    u32 fogcol;
    float fixAlpha;
    float texW, texH;
    float minu, maxu, minv, maxv;
    u8 samplerIdx;          /* bit 0: linear, bit 1: repeatU, bit 2: repeatV */
    u8 isFeedback;
    u8 texIsRt;
    u8 pad;
    u32 texRtFbp;
    u32 texCacheSlot;       /* index into s_TexCache, or ~0u for white/RT */
} HwDrawCall;

/* ---- dynamic arrays ---- */

static HwVertex *s_Verts;
static u32 s_VertCount, s_VertRoom;
static HwDrawCall *s_Draws;
static u32 s_DrawCount, s_DrawRoom;

/* Staging buffer for newly decoded RGBA8 textures waiting for main-thread GPU upload */
typedef struct HwPendingTex {
    u32 slot;
    u32 width, height;
    u32 byteOffset;
} HwPendingTex;

static u8 *s_TexStaging;
static u32 s_TexStagingSize, s_TexStagingRoom;
static HwPendingTex *s_PendingTex;
static u32 s_PendingTexCount, s_PendingTexRoom;

static void *growArray(void *ptr, u32 *room, u32 need, size_t elemSize)
{
    if (need <= *room) {
        return ptr;
    }
    u32 next = *room ? *room * 2 : 1024;
    while (next < need) {
        next *= 2;
    }
    void *p = realloc(ptr, (size_t)next * elemSize);
    if (!p) {
        ffxFatal("hw: out of memory");
    }
    *room = next;
    return p;
}

/* ---- texture cache (CPU key lookup + GPU SDL_GPUTexture) ---- */

enum { TEX_CACHE_SIZE = 4096, TEX_HASH_SIZE = 16384, TEX_HASH_MASK = TEX_HASH_SIZE - 1 };

typedef struct HwTexEntry {
    u64 key;
    u32 width, height;
    u32 lastUsed;
    SDL_GPUTexture *gpuTex;
    u32 gpuW, gpuH;
    u8 valid;
} HwTexEntry;

static HwTexEntry s_TexCache[TEX_CACHE_SIZE];
static s16 s_TexHash[TEX_HASH_SIZE]; /* -1 = empty, else index into s_TexCache */
static int s_TexHashInited;
static u32 s_TexUseCounter;
static u32 s_GsWriteGen = 1;
static u32 s_PageGen[GS_PAGES];
static u32 s_RtGen = 1;

static void resetTexHash(void)
{
    for (u32 i = 0; i < TEX_HASH_SIZE; i++) {
        s_TexHash[i] = -1;
    }
    for (u32 i = 0; i < TEX_CACHE_SIZE; i++) {
        if (s_TexCache[i].valid) {
            u32 h = (u32)(s_TexCache[i].key ^ (s_TexCache[i].key >> 32)) & TEX_HASH_MASK;
            while (s_TexHash[h] >= 0) {
                h = (h + 1) & TEX_HASH_MASK;
            }
            s_TexHash[h] = (s16)i;
        }
    }
    s_TexHashInited = 1;
}

static u64 fnv64(const void *data, size_t len, u64 h)
{
    const u8 *p = (const u8 *)data;
    for (size_t i = 0; i < len; i++) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

static u64 hashPalette(const u32 *pal, u32 tpsm)
{
    if (!pal) {
        return 0;
    }
    u32 entries = (tpsm == PSMT8 || tpsm == PSMT8H) ? 256 : 16;
    return fnv64(pal, entries * 4, 14695981039346656037ull);
}

static u32 findOrAllocTexSlot(u64 key, int *hit)
{
    if (!s_TexHashInited) {
        resetTexHash();
    }
    u32 h = (u32)(key ^ (key >> 32)) & TEX_HASH_MASK;
    while (s_TexHash[h] >= 0) {
        u32 idx = (u32)s_TexHash[h];
        if (s_TexCache[idx].valid && s_TexCache[idx].key == key) {
            s_TexCache[idx].lastUsed = ++s_TexUseCounter;
            *hit = 1;
            return idx;
        }
        h = (h + 1) & TEX_HASH_MASK;
    }
    /* Miss: find free slot or LRU slot */
    u32 oldest = 0, oldestUse = ~0u;
    for (u32 i = 0; i < TEX_CACHE_SIZE; i++) {
        if (!s_TexCache[i].valid) {
            oldest = i;
            oldestUse = 0;
            break;
        }
        if (s_TexCache[i].lastUsed < oldestUse) {
            oldestUse = s_TexCache[i].lastUsed;
            oldest = i;
        }
    }
    int evicted = s_TexCache[oldest].valid;
    s_TexCache[oldest].valid = 1;
    s_TexCache[oldest].key = key;
    s_TexCache[oldest].lastUsed = ++s_TexUseCounter;
    if (evicted) {
        resetTexHash();
    } else {
        s_TexHash[h] = (s16)oldest;
    }
    *hit = 0;
    return oldest;
}

static u8 *allocTexStaging(u32 slot, u32 w, u32 h)
{
    u32 bytes = w * h * 4;
    u32 aligned = (s_TexStagingSize + 15u) & ~15u;

    s_TexStaging = growArray(s_TexStaging, &s_TexStagingRoom, aligned + bytes, 1);
    s_PendingTex = growArray(s_PendingTex, &s_PendingTexRoom, s_PendingTexCount + 1, sizeof(*s_PendingTex));
    s_PendingTex[s_PendingTexCount].slot = slot;
    s_PendingTex[s_PendingTexCount].width = w;
    s_PendingTex[s_PendingTexCount].height = h;
    s_PendingTex[s_PendingTexCount].byteOffset = aligned;
    s_PendingTexCount++;
    s_TexStagingSize = aligned + bytes;
    s_TexCache[slot].width = w;
    s_TexCache[slot].height = h;
    return s_TexStaging + aligned;
}

static u32 expand16Texel(u16 c, u32 ta0, u32 ta1, int aem)
{
    u32 r = (c & 0x1Fu) << 3;
    u32 g = ((c >> 5) & 0x1Fu) << 3;
    u32 b = ((c >> 10) & 0x1Fu) << 3;
    u32 a = (c & 0x8000u) ? ta1 : (aem && c == 0 ? 0u : ta0);
    return r | (g << 8) | (b << 16) | (a << 24);
}

static void decodeLinearImage(u32 *dst, const Texture *img, const GsState *s, const u32 *pal)
{
    u32 count = img->width * img->height, i;
    u32 psm = img->format;
    int aem = (s->flags & GS_AEM) != 0;

    if (s->flags & GS_INDEXED) {
        if (psm == PSMT8 || psm == PSMT8H) {
            const u8 *src = img->pixels;
            for (i = 0; i < count; i++) {
                dst[i] = pal ? pal[src[i]] : 0xFFFFFFFFu;
            }
        } else {
            const u8 *src = img->pixels;
            for (i = 0; i < count; i++) {
                u32 idx = (i & 1u) ? (src[i >> 1] >> 4) : (src[i >> 1] & 15u);
                dst[i] = pal ? pal[idx] : 0xFFFFFFFFu;
            }
        }
    } else if ((psm & 7u) == 2u) {
        const u16 *src = (const u16 *)img->pixels;
        for (i = 0; i < count; i++) {
            dst[i] = expand16Texel(src[i], s->ta0, s->ta1, aem);
        }
    } else if (psm == PSMCT24) {
        const u32 *src = (const u32 *)img->pixels;
        for (i = 0; i < count; i++) {
            u32 c = src[i] & 0xFFFFFFu;
            u32 a = (aem && c == 0) ? 0u : s->ta0;
            dst[i] = c | (a << 24);
        }
    } else {
        memcpy(dst, img->pixels, count * 4);
    }
}

static void decodeGsMemoryTexture(u32 *dst, const GsState *s, const u32 *pal, u32 w, u32 h)
{
    int aem = (s->flags & GS_AEM) != 0;
    GsPages pages = { 0 };

    gsTexturePages(s, &pages);
    textureRestore(&pages);
    for (u32 y = 0; y < h; y++) {
        for (u32 x = 0; x < w; x++) {
            u32 c = gsReadPixel(s->tpsm, s->tbp0, s->tbw0, x, y);
            if (s->flags & GS_INDEXED) {
                u32 mask = (s->tpsm == PSMT8 || s->tpsm == PSMT8H) ? 0xFFu : 0xFu;
                dst[y * w + x] = pal ? pal[c & mask] : 0xFFFFFFFFu;
            } else if ((s->tpsm & 7u) == 2u) {
                dst[y * w + x] = expand16Texel((u16)c, s->ta0, s->ta1, aem);
            } else if (s->tpsm == PSMCT24) {
                u32 rgb = c & 0xFFFFFFu;
                u32 a = (aem && rgb == 0) ? 0u : s->ta0;
                dst[y * w + x] = rgb | (a << 24);
            } else {
                dst[y * w + x] = c;
            }
        }
    }
}

/* ---- render target & depth buffer caches ---- */

enum { MAX_RTS = 128, MAX_DEPTHS = 32 };

typedef struct HwRT {
    u32 fbp, fbw;
    u32 lw, lh;             /* logical PS2 size */
    int scale;
    SDL_GPUTexture *tex;
    SDL_GPUTexture *clean3dTex;
    u8 valid, drawn, cleared, cpuDirty, hasClean3d;
} HwRT;

typedef struct HwDepth {
    u32 zbp;
    u32 lw, lh;
    int scale;
    SDL_GPUTexture *tex;
    u8 valid, cleared;
} HwDepth;

static HwRT s_RTs[MAX_RTS];
static HwDepth s_Depths[MAX_DEPTHS];
static GsPages s_DrawnPages;
static GsPages s_CpuDirtyPages;

static HwRT *findRT(u32 fbp, u32 fbw)
{
    for (int i = 0; i < MAX_RTS; i++) {
        if (s_RTs[i].valid && s_RTs[i].fbp == fbp && (!fbw || s_RTs[i].fbw == fbw)) {
            return &s_RTs[i];
        }
    }
    return NULL;
}

static u32 rtPageCount(const HwRT *rt)
{
    u32 pw = rt->fbw ? rt->fbw : 8;
    u32 ph = (rt->lh + 31u) / 32u;
    return pw * ph;
}

static int rtHasCpuDirtyPages(u32 fbp)
{
    u32 base = fbp / 32u;
    if (base >= 512u) {
        return 0;
    }
    return (int)((s_CpuDirtyPages.bits[base / 64] >> (base % 64)) & 1ull);
}

static HwRT *getOrCreateRT(u32 fbp, u32 fbw)
{
    if (!fbw) {
        fbw = 8;
    }
    u32 lw = fbw * 64;
    u32 lh = lw <= 768 ? 576 : 512;
    int freeSlot = -1;

    for (int i = 0; i < MAX_RTS; i++) {
        if (s_RTs[i].valid && s_RTs[i].fbp == fbp) {
            if (s_RTs[i].fbw == fbw && s_RTs[i].scale == gsScale && s_RTs[i].tex) {
                if (!s_RTs[i].drawn && rtHasCpuDirtyPages(fbp)) {
                    s_RTs[i].cpuDirty = 1;
                }
                return &s_RTs[i];
            }
            if (s_RTs[i].tex) {
                SDL_ReleaseGPUTexture(sdlDevice(), s_RTs[i].tex);
                s_RTs[i].tex = NULL;
            }
            if (s_RTs[i].clean3dTex) {
                SDL_ReleaseGPUTexture(sdlDevice(), s_RTs[i].clean3dTex);
                s_RTs[i].clean3dTex = NULL;
            }
            freeSlot = i;
            break;
        }
        if (!s_RTs[i].valid && freeSlot < 0) {
            freeSlot = i;
        }
    }
    if (freeSlot < 0) {
        freeSlot = 0;
        if (s_RTs[0].tex) {
            SDL_ReleaseGPUTexture(sdlDevice(), s_RTs[0].tex);
            s_RTs[0].tex = NULL;
        }
        if (s_RTs[0].clean3dTex) {
            SDL_ReleaseGPUTexture(sdlDevice(), s_RTs[0].clean3dTex);
            s_RTs[0].clean3dTex = NULL;
        }
    }
    SDL_GPUTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        .width = lw * (u32)gsScale,
        .height = lh * (u32)gsScale,
        .layer_count_or_depth = 1,
        .num_levels = 1,
    };
    HwRT *rt = &s_RTs[freeSlot];
    memset(rt, 0, sizeof(*rt));
    rt->fbp = fbp;
    rt->fbw = fbw;
    rt->lw = lw;
    rt->lh = lh;
    rt->scale = gsScale;
    rt->tex = SDL_CreateGPUTexture(sdlDevice(), &info);
    if (!rt->tex) {
        ffxFatal("hw: RT create failed: %s", SDL_GetError());
    }
    rt->valid = 1;
    rt->cpuDirty = (u8)rtHasCpuDirtyPages(fbp);
    return rt;
}

static HwDepth *getOrCreateDepth(u32 zbp, u32 lw, u32 lh)
{
    int freeSlot = -1;

    for (int i = 0; i < MAX_DEPTHS; i++) {
        if (s_Depths[i].valid && s_Depths[i].zbp == zbp &&
            s_Depths[i].lw == lw && s_Depths[i].lh == lh && s_Depths[i].scale == gsScale && s_Depths[i].tex) {
            return &s_Depths[i];
        }
        if (!s_Depths[i].valid && freeSlot < 0) {
            freeSlot = i;
        }
    }
    if (freeSlot < 0) {
        freeSlot = 0;
        if (s_Depths[0].tex) {
            SDL_ReleaseGPUTexture(sdlDevice(), s_Depths[0].tex);
            s_Depths[0].tex = NULL;
        }
    }
    SDL_GPUTextureCreateInfo info = {
        .type = SDL_GPU_TEXTURETYPE_2D,
        .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        .usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        .width = lw * (u32)gsScale,
        .height = lh * (u32)gsScale,
        .layer_count_or_depth = 1,
        .num_levels = 1,
    };
    HwDepth *d = &s_Depths[freeSlot];
    memset(d, 0, sizeof(*d));
    d->zbp = zbp;
    d->lw = lw;
    d->lh = lh;
    d->scale = gsScale;
    d->tex = SDL_CreateGPUTexture(sdlDevice(), &info);
    if (!d->tex) {
        ffxFatal("hw: depth create failed: %s", SDL_GetError());
    }
    d->valid = 1;
    return d;
}

/* ---- GPU objects & pipeline cache ---- */

static int s_HwOpen;
static SDL_GPUShader *s_VertShader, *s_FragShader;
static SDL_GPUBuffer *s_VertBuffer;
static u32 s_VertBufferSize;
static SDL_GPUTransferBuffer *s_VertTransfer, *s_TexTransfer;
static u32 s_VertTransferSize, s_TexTransferSize;
static SDL_GPUTexture *s_WhiteTex, *s_FeedbackScratch, *s_DisplayTex;
static u32 s_FeedbackW, s_FeedbackH;
static int s_DisplayScale;
static SDL_GPUGraphicsPipeline *s_RtCompPipe;
static SDL_GPUTexture *s_RtShadowTex, *s_RtReflTex, *s_RtOutTex, *s_RtCleanDispTex;
static u32 s_RtCleanDispW, s_RtCleanDispH;
static SDL_GPUTransferBuffer *s_RtUploadTb;
static u32 s_RtTexW, s_RtTexH, s_RtOutW, s_RtOutH, s_RtUploadSize;
static u8 *s_RtShadowCpu;
static float *s_RtReflCpu;
static u32 s_RtCpuCap;
static float s_LastOfx = 1792.0f, s_LastOfy = 1840.0f;
static SDL_GPUSampler *s_Samplers[8]; /* bit0: linear, bit1: repeatU, bit2: repeatV */
static int s_SamplerAniso = -1;
static SDL_GPUFence *s_HwFences[2];

enum { MAX_PIPES = 256 };
typedef struct HwPipeEntry {
    u32 key;
    SDL_GPUGraphicsPipeline *pipe;
} HwPipeEntry;
static HwPipeEntry s_Pipes[MAX_PIPES];
static u32 s_PipeCount;

static struct {
    unsigned long long frames, draws, verts, texUploads, texHits, feedbacks;
} s_HwStats;

/* Encode PS2 blend mode (alpha register low byte) into a canonical 5-bit ID */
enum {
    HW_BLEND_NONE = 0,
    HW_BLEND_SRC_ALPHA,          /* Cs*As + Cd*(1-As) */
    HW_BLEND_DST_ALPHA,          /* Cs*Ad + Cd*(1-Ad) */
    HW_BLEND_FIX_ALPHA,          /* Cs*FIX + Cd*(1-FIX) */
    HW_BLEND_ADD_SRC,            /* Cs*As + Cd */
    HW_BLEND_ADD_DST,            /* Cs*Ad + Cd */
    HW_BLEND_ADD_FIX,            /* Cs*FIX + Cd */
    HW_BLEND_SUB_SRC,            /* Cd - Cs*As */
    HW_BLEND_SUB_DST,            /* Cd - Cs*Ad */
    HW_BLEND_SUB_FIX,            /* Cd - Cs*FIX */
    HW_BLEND_MOD_SRC,            /* Cs*As */
    HW_BLEND_MOD_FIX,            /* Cs*FIX */
    HW_BLEND_KEEP_DST,           /* Cd */
    HW_BLEND_ZERO,               /* 0 */
    HW_BLEND_ADD_ONE_SRC,        /* Cs + Cd*As */
    HW_BLEND_ADD_ONE_FIX,        /* Cs + Cd*FIX */
    HW_BLEND_DST_MUL_SRC,        /* Cd*As */
    HW_BLEND_DST_MUL_FIX,        /* Cd*FIX */
    HW_BLEND_DST_INV_SRC,        /* Cd*(1-As) */
    HW_BLEND_DST_INV_DST,        /* Cd*(1-Ad) */
    HW_BLEND_DST_INV_FIX,        /* Cd*(1-FIX) */
    HW_BLEND_BRIGHTEN_SRC,       /* (Cd-Cs)*As + Cd => Cd*(1 + As - Cs*As) */
};

static u32 classifyBlend(u32 alpha, u32 *alphaMode)
{
    u32 a = alpha & 3u, b = (alpha >> 2) & 3u, c = (alpha >> 4) & 3u, d = (alpha >> 6) & 3u;

    *alphaMode = (c == 0u) ? 1u : 0u;
    if (a == b) {
        *alphaMode = 0u;
        if (d == 0u) return HW_BLEND_NONE;
        if (d == 1u) return HW_BLEND_KEEP_DST;
        return HW_BLEND_ZERO;
    }
    /* Standard alpha blend: (Cs - Cd) * C + Cd */
    if (a == 0u && b == 1u && d == 1u) {
        return c == 0u ? HW_BLEND_SRC_ALPHA : c == 1u ? HW_BLEND_DST_ALPHA : HW_BLEND_FIX_ALPHA;
    }
    /* Additive: (Cs - 0) * C + Cd */
    if (a == 0u && b == 2u && d == 1u) {
        return c == 0u ? HW_BLEND_ADD_SRC : c == 1u ? HW_BLEND_ADD_DST : HW_BLEND_ADD_FIX;
    }
    /* Subtractive: (0 - Cs) * C + Cd */
    if (a == 2u && b == 0u && d == 1u) {
        return c == 0u ? HW_BLEND_SUB_SRC : c == 1u ? HW_BLEND_SUB_DST : HW_BLEND_SUB_FIX;
    }
    /* Brighten / logo glow: (Cd - Cs) * C + Cd (PS2 alpha 0x41) */
    if (a == 1u && b == 0u && d == 1u) {
        *alphaMode = 2u;
        return HW_BLEND_BRIGHTEN_SRC;
    }
    /* Darken / shadow: (0 - Cd) * C + Cd = Cd * (1 - C) */
    if (a == 2u && b == 1u && d == 1u) {
        return c == 0u ? HW_BLEND_DST_INV_SRC : c == 1u ? HW_BLEND_DST_INV_DST : HW_BLEND_DST_INV_FIX;
    }
    /* Cs * C */
    if (a == 0u && b == 2u && d == 2u) {
        return c == 0u ? HW_BLEND_MOD_SRC : HW_BLEND_MOD_FIX;
    }
    /* Cs + Cd * C */
    if (a == 1u && b == 2u && d == 0u) {
        return c == 0u ? HW_BLEND_ADD_ONE_SRC : HW_BLEND_ADD_ONE_FIX;
    }
    /* Cd * C */
    if (a == 1u && b == 2u && d == 2u) {
        return c == 0u ? HW_BLEND_DST_MUL_SRC : HW_BLEND_DST_MUL_FIX;
    }
    /* Fallback: standard alpha blend */
    return c == 0u ? HW_BLEND_SRC_ALPHA : c == 1u ? HW_BLEND_DST_ALPHA : HW_BLEND_FIX_ALPHA;
}

static void fillBlendState(SDL_GPUColorTargetBlendState *bs, u32 mode)
{
    memset(bs, 0, sizeof(*bs));
    if (mode == HW_BLEND_NONE) {
        bs->enable_blend = false;
        return;
    }
    bs->enable_blend = true;
    bs->color_blend_op = SDL_GPU_BLENDOP_ADD;
    bs->alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    bs->src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    bs->dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
    switch (mode) {
    case HW_BLEND_SRC_ALPHA:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        break;
    case HW_BLEND_DST_ALPHA:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_DST_ALPHA;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
        break;
    case HW_BLEND_FIX_ALPHA:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR;
        break;
    case HW_BLEND_ADD_SRC:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;
    case HW_BLEND_ADD_DST:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_DST_ALPHA;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;
    case HW_BLEND_ADD_FIX:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;
    case HW_BLEND_SUB_SRC:
        bs->color_blend_op = SDL_GPU_BLENDOP_REVERSE_SUBTRACT;
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;
    case HW_BLEND_SUB_DST:
        bs->color_blend_op = SDL_GPU_BLENDOP_REVERSE_SUBTRACT;
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_DST_ALPHA;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;
    case HW_BLEND_SUB_FIX:
        bs->color_blend_op = SDL_GPU_BLENDOP_REVERSE_SUBTRACT;
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;
    case HW_BLEND_MOD_SRC:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        break;
    case HW_BLEND_MOD_FIX:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        break;
    case HW_BLEND_KEEP_DST:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;
    case HW_BLEND_ZERO:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        break;
    case HW_BLEND_ADD_ONE_SRC:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        break;
    case HW_BLEND_ADD_ONE_FIX:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
        break;
    case HW_BLEND_DST_MUL_SRC:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
        break;
    case HW_BLEND_DST_MUL_FIX:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_CONSTANT_COLOR;
        break;
    case HW_BLEND_DST_INV_SRC:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
        break;
    case HW_BLEND_DST_INV_DST:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA;
        break;
    case HW_BLEND_DST_INV_FIX:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_CONSTANT_COLOR;
        break;
    case HW_BLEND_BRIGHTEN_SRC:
        bs->src_color_blendfactor = SDL_GPU_BLENDFACTOR_DST_COLOR;
        bs->dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
        break;
    default:
        bs->enable_blend = false;
        break;
    }
}

static SDL_GPUGraphicsPipeline *getPipeline(u32 key)
{
    for (u32 i = 0; i < s_PipeCount; i++) {
        if (s_Pipes[i].key == key) {
            return s_Pipes[i].pipe;
        }
    }
    u32 blendMode = key & 31u;
    u32 ztst = (key >> 5) & 3u;
    u32 zwrite = (key >> 7) & 1u;
    u32 colorMask = (key >> 8) & 15u;

    SDL_GPUVertexBufferDescription vbDesc = {
        .slot = 0,
        .pitch = sizeof(HwVertex),
        .input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX,
    };
    SDL_GPUVertexAttribute attrs[3] = {
        { .location = 0, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, .offset = 0 },
        { .location = 1, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4, .offset = 16 },
        { .location = 2, .buffer_slot = 0, .format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM, .offset = 32 },
    };
    SDL_GPUColorTargetDescription colorDesc = {
        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
    };
    fillBlendState(&colorDesc.blend_state, blendMode);
    colorDesc.blend_state.enable_color_write_mask = (colorMask != 15u);
    colorDesc.blend_state.color_write_mask = (SDL_GPUColorComponentFlags)colorMask;

    static const SDL_GPUCompareOp zOps[4] = {
        SDL_GPU_COMPAREOP_NEVER,
        SDL_GPU_COMPAREOP_ALWAYS,
        SDL_GPU_COMPAREOP_GREATER_OR_EQUAL,
        SDL_GPU_COMPAREOP_GREATER,
    };
    SDL_GPUGraphicsPipelineCreateInfo info = {
        .vertex_shader = s_VertShader,
        .fragment_shader = s_FragShader,
        .vertex_input_state = {
            .vertex_buffer_descriptions = &vbDesc,
            .num_vertex_buffers = 1,
            .vertex_attributes = attrs,
            .num_vertex_attributes = 3,
        },
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .rasterizer_state = {
            .fill_mode = SDL_GPU_FILLMODE_FILL,
            .cull_mode = SDL_GPU_CULLMODE_NONE,
            .front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE,
        },
        .depth_stencil_state = {
            .compare_op = zOps[ztst],
            .enable_depth_test = (ztst != 1u || zwrite != 0u),
            .enable_depth_write = (zwrite != 0u),
        },
        .target_info = {
            .color_target_descriptions = &colorDesc,
            .num_color_targets = 1,
            .depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
            .has_depth_stencil_target = true,
        },
    };
    SDL_GPUGraphicsPipeline *p = SDL_CreateGPUGraphicsPipeline(sdlDevice(), &info);
    if (!p) {
        ffxFatal("hw: graphics pipeline failed: %s", SDL_GetError());
    }
    if (s_PipeCount < MAX_PIPES) {
        s_Pipes[s_PipeCount].key = key;
        s_Pipes[s_PipeCount].pipe = p;
        s_PipeCount++;
    }
    return p;
}

static void ensureSamplers(void)
{
    int aniso = ffxOptions.aniso;
    if (s_SamplerAniso == aniso && s_Samplers[0]) {
        return;
    }
    SDL_GPUDevice *dev = sdlDevice();
    for (int i = 0; i < 8; i++) {
        if (s_Samplers[i]) {
            SDL_ReleaseGPUSampler(dev, s_Samplers[i]);
            s_Samplers[i] = NULL;
        }
        int lin = i & 1;
        int repU = (i >> 1) & 1;
        int repV = (i >> 2) & 1;
        SDL_GPUSamplerCreateInfo si = {
            .min_filter = lin ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST,
            .mag_filter = lin ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST,
            .mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST,
            .address_mode_u = repU ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
            .address_mode_v = repV ? SDL_GPU_SAMPLERADDRESSMODE_REPEAT : SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
            .address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE,
            .enable_anisotropy = (lin && aniso > 0),
            .max_anisotropy = aniso >= 2 ? 8.0f : 4.0f,
        };
        s_Samplers[i] = SDL_CreateGPUSampler(dev, &si);
    }
    s_SamplerAniso = aniso;
}

/* ---- recording and submitting to SDL3 GPU ---- */

static void hwSendCommands(SDL_GPUCommandBuffer *commands, int wait)
{
    SDL_GPUDevice *dev = sdlDevice();
    SDL_GPUFence *oldest = s_HwFences[0], *next;

    if (oldest && !SDL_WaitForGPUFences(dev, true, &oldest, 1)) {
        ffxFatal("hw: fence wait failed: %s", SDL_GetError());
    }
    next = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    if (!next) {
        ffxFatal("hw: submit failed: %s", SDL_GetError());
    }
    if (oldest) {
        SDL_ReleaseGPUFence(dev, oldest);
    }
    s_HwFences[0] = s_HwFences[1];
    s_HwFences[1] = next;
    if (wait && !SDL_WaitForGPUFences(dev, true, &next, 1)) {
        ffxFatal("hw: fence wait failed: %s", SDL_GetError());
    }
}

static void hwRecord(SDL_GPUCommandBuffer *commands)
{
    SDL_GPUDevice *dev = sdlDevice();

    if (!s_DrawCount) {
        return;
    }
    ensureSamplers();

    /* 1. Upload vertices and any newly decoded textures in ONE copy pass */
    u32 vBytes = s_VertCount * sizeof(HwVertex);
    if (vBytes > s_VertBufferSize || !s_VertBuffer) {
        if (s_VertBuffer) SDL_ReleaseGPUBuffer(dev, s_VertBuffer);
        s_VertBufferSize = vBytes * 2 > 262144 ? vBytes * 2 : 262144;
        SDL_GPUBufferCreateInfo bi = { .usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = s_VertBufferSize };
        s_VertBuffer = SDL_CreateGPUBuffer(dev, &bi);
    }
    if (vBytes > s_VertTransferSize || !s_VertTransfer) {
        if (s_VertTransfer) SDL_ReleaseGPUTransferBuffer(dev, s_VertTransfer);
        s_VertTransferSize = vBytes * 2 > 262144 ? vBytes * 2 : 262144;
        SDL_GPUTransferBufferCreateInfo ti = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = s_VertTransferSize };
        s_VertTransfer = SDL_CreateGPUTransferBuffer(dev, &ti);
    }
    void *vMap = SDL_MapGPUTransferBuffer(dev, s_VertTransfer, true);
    memcpy(vMap, s_Verts, vBytes);
    SDL_UnmapGPUTransferBuffer(dev, s_VertTransfer);

    if (s_PendingTexCount) {
        if (s_TexStagingSize > s_TexTransferSize || !s_TexTransfer) {
            if (s_TexTransfer) SDL_ReleaseGPUTransferBuffer(dev, s_TexTransfer);
            s_TexTransferSize = s_TexStagingSize * 2 > 1048576 ? s_TexStagingSize * 2 : 1048576;
            SDL_GPUTransferBufferCreateInfo ti = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = s_TexTransferSize };
            s_TexTransfer = SDL_CreateGPUTransferBuffer(dev, &ti);
        }
        void *tMap = SDL_MapGPUTransferBuffer(dev, s_TexTransfer, true);
        memcpy(tMap, s_TexStaging, s_TexStagingSize);
        SDL_UnmapGPUTransferBuffer(dev, s_TexTransfer);
    }

    SDL_GPUCopyPass *copy = SDL_BeginGPUCopyPass(commands);
    {
        SDL_GPUTransferBufferLocation from = { s_VertTransfer, 0 };
        SDL_GPUBufferRegion to = { s_VertBuffer, 0, vBytes };
        SDL_UploadToGPUBuffer(copy, &from, &to, true);
    }
    for (u32 i = 0; i < s_PendingTexCount; i++) {
        HwPendingTex *pt = &s_PendingTex[i];
        HwTexEntry *e = &s_TexCache[pt->slot];
        if (!e->gpuTex || e->gpuW != pt->width || e->gpuH != pt->height) {
            if (e->gpuTex) SDL_ReleaseGPUTexture(dev, e->gpuTex);
            SDL_GPUTextureCreateInfo ti = {
                .type = SDL_GPU_TEXTURETYPE_2D,
                .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
                .width = pt->width,
                .height = pt->height,
                .layer_count_or_depth = 1,
                .num_levels = 1,
            };
            e->gpuTex = SDL_CreateGPUTexture(dev, &ti);
            e->gpuW = pt->width;
            e->gpuH = pt->height;
        }
        SDL_GPUTextureTransferInfo from = { .transfer_buffer = s_TexTransfer, .offset = pt->byteOffset };
        SDL_GPUTextureRegion to = { .texture = e->gpuTex, .w = pt->width, .h = pt->height, .d = 1 };
        SDL_UploadToGPUTexture(copy, &from, &to, true);
        s_HwStats.texUploads++;
    }
    SDL_EndGPUCopyPass(copy);

    /* 2. Execute hardware render passes, batching consecutive draws that share (fbp, fbw, zbp) */
    SDL_GPURenderPass *pass = NULL;
    u32 curFbp = ~0u, curFbw = ~0u, curZbp = ~0u, curPipeKey = ~0u;
    HwRT *curRt = NULL;
    int last3dDraw = -1;
    if (ffxOptions.raytracing > RT_MODE_OFF) {
        for (int idx = (int)s_DrawCount - 1; idx >= 0; idx--) {
            const HwDrawCall *d3 = &s_Draws[idx];
            u32 ztst = (d3->pipeKey >> 5) & 3u;
            /* 3D geometry uses depth compare GEQUAL/GREATER (ztst >= 2); 2D HUD/minimap uses ALWAYS (1) */
            if (d3->fbw >= 8 && ztst >= 2u && !d3->texIsRt) {
                last3dDraw = idx;
                break;
            }
        }
    }

    for (u32 i = 0; i < s_DrawCount; i++) {
        const HwDrawCall *dc = &s_Draws[i];
        int needFeedbackCopy = dc->isFeedback && dc->texIsRt && dc->texRtFbp == dc->fbp;

        if (!pass || dc->fbp != curFbp || dc->fbw != curFbw || dc->zbp != curZbp || needFeedbackCopy) {
            if (pass) {
                SDL_EndGPURenderPass(pass);
                pass = NULL;
            }
            curRt = getOrCreateRT(dc->fbp, dc->fbw);
            HwDepth *depth = getOrCreateDepth(dc->zbp, curRt->lw, curRt->lh);

            /* If CPU/IPU DMA wrote into this RT's VRAM (e.g. FMV backdrop behind 3D geometry),
             * upload those GS VRAM pixels into curRt->tex before starting the 3D render pass. */
            if (curRt->cpuDirty) {
                static SDL_GPUTexture *s_BgTex;
                static u32 s_BgW, s_BgH;
                static SDL_GPUTransferBuffer *s_BgTb;
                static u32 s_BgTbSize;
                u32 lw = curRt->lw, lh = curRt->lh;
                u32 bytes = lw * lh * 4u;
                GsPages rtPages = { 0 };
                u32 base = curRt->fbp / 32u;
                u32 pCount = rtPageCount(curRt);
                if (base + pCount > 512u) pCount = base < 512u ? 512u - base : 0u;
                for (u32 p = base; p < base + pCount; p++) {
                    rtPages.bits[p / 64] |= 1ull << (p % 64);
                    s_CpuDirtyPages.bits[p / 64] &= ~(1ull << (p % 64));
                }
                textureRestore(&rtPages);
                if (!s_BgTex || s_BgW != lw || s_BgH != lh) {
                    if (s_BgTex) SDL_ReleaseGPUTexture(dev, s_BgTex);
                    SDL_GPUTextureCreateInfo bi = {
                        .type = SDL_GPU_TEXTURETYPE_2D,
                        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                        .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
                        .width = lw, .height = lh, .layer_count_or_depth = 1, .num_levels = 1,
                    };
                    s_BgTex = SDL_CreateGPUTexture(dev, &bi);
                    s_BgW = lw;
                    s_BgH = lh;
                }
                if (bytes > s_BgTbSize) {
                    if (s_BgTb) SDL_ReleaseGPUTransferBuffer(dev, s_BgTb);
                    SDL_GPUTransferBufferCreateInfo ti = {
                        .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
                        .size = bytes,
                    };
                    s_BgTb = SDL_CreateGPUTransferBuffer(dev, &ti);
                    s_BgTbSize = bytes;
                }
                u32 *dst = SDL_MapGPUTransferBuffer(dev, s_BgTb, true);
                u32 psm = dc->fpsm;
                for (u32 y = 0; y < lh; y++) {
                    u32 *row = dst + (size_t)y * lw;
                    for (u32 x = 0; x < lw; x++) {
                        u32 px = gsReadPixel(psm, curRt->fbp, curRt->fbw, x, y);
                        if (psm == 1u) {
                            px |= 0x80000000u;
                        } else if (psm == 2u || psm == 10u) {
                            u32 r = (px & 0x1Fu) << 3;
                            u32 g = ((px >> 5) & 0x1Fu) << 3;
                            u32 b = ((px >> 10) & 0x1Fu) << 3;
                            u32 a = (px & 0x8000u) ? 0x80u : 0u;
                            px = r | (g << 8) | (b << 16) | (a << 24);
                        }
                        row[x] = px;
                    }
                }
                SDL_UnmapGPUTransferBuffer(dev, s_BgTb);
                SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(commands);
                SDL_GPUTextureTransferInfo from = { .transfer_buffer = s_BgTb, .offset = 0 };
                SDL_GPUTextureRegion to = { .texture = s_BgTex, .w = lw, .h = lh, .d = 1 };
                SDL_UploadToGPUTexture(cp, &from, &to, true);
                SDL_EndGPUCopyPass(cp);
                SDL_GPUBlitInfo blit = {
                    .source = { .texture = s_BgTex, .w = lw, .h = lh },
                    .destination = { .texture = curRt->tex, .w = lw * (u32)gsScale, .h = lh * (u32)gsScale },
                    .load_op = SDL_GPU_LOADOP_DONT_CARE,
                    .filter = SDL_GPU_FILTER_LINEAR,
                };
                SDL_BlitGPUTexture(commands, &blit);
                curRt->cpuDirty = 0;
                curRt->cleared = 1;
            }

            if (needFeedbackCopy) {
                u32 fw = curRt->lw * (u32)gsScale, fh = curRt->lh * (u32)gsScale;
                if (!s_FeedbackScratch || s_FeedbackW != fw || s_FeedbackH != fh) {
                    if (s_FeedbackScratch) SDL_ReleaseGPUTexture(dev, s_FeedbackScratch);
                    SDL_GPUTextureCreateInfo fi = {
                        .type = SDL_GPU_TEXTURETYPE_2D,
                        .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                        .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
                        .width = fw, .height = fh, .layer_count_or_depth = 1, .num_levels = 1,
                    };
                    s_FeedbackScratch = SDL_CreateGPUTexture(dev, &fi);
                    s_FeedbackW = fw;
                    s_FeedbackH = fh;
                }
                SDL_GPUBlitInfo blit = {
                    .source = { .texture = curRt->tex, .w = fw, .h = fh },
                    .destination = { .texture = s_FeedbackScratch, .w = fw, .h = fh },
                    .load_op = SDL_GPU_LOADOP_DONT_CARE,
                    .filter = SDL_GPU_FILTER_NEAREST,
                };
                SDL_BlitGPUTexture(commands, &blit);
                s_HwStats.feedbacks++;
            }

            SDL_GPUColorTargetInfo colorTarget = {
                .texture = curRt->tex,
                .clear_color = { 0, 0, 0, 0 },
                .load_op = curRt->cleared ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_STORE,
            };
            SDL_GPUDepthStencilTargetInfo depthTarget = {
                .texture = depth->tex,
                .clear_depth = 0.0f,
                .load_op = depth->cleared ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_STORE,
                .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
                .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE,
            };
            curRt->cleared = 1;
            if (!curRt->drawn) {
                curRt->drawn = 1;
                s_RtGen++;
            }
            depth->cleared = 1;

            pass = SDL_BeginGPURenderPass(commands, &colorTarget, 1, &depthTarget);
            SDL_GPUViewport vp = { 0, 0, (float)(curRt->lw * (u32)gsScale), (float)(curRt->lh * (u32)gsScale), 0.0f, 1.0f };
            SDL_SetGPUViewport(pass, &vp);
            SDL_GPUBufferBinding vb = { .buffer = s_VertBuffer, .offset = 0 };
            SDL_BindGPUVertexBuffers(pass, 0, &vb, 1);

            float vpUniform[4] = { 2.0f / (float)curRt->lw, 2.0f / (float)curRt->lh, 0.0f, 0.0f };
            SDL_PushGPUVertexUniformData(commands, 0, vpUniform, sizeof(vpUniform));

            curFbp = dc->fbp;
            curFbw = dc->fbw;
            curZbp = dc->zbp;
            curPipeKey = ~0u;
        }

        if (dc->pipeKey != curPipeKey) {
            SDL_BindGPUGraphicsPipeline(pass, getPipeline(dc->pipeKey));
            curPipeKey = dc->pipeKey;
        }
        SDL_SetGPUBlendConstants(pass, (SDL_FColor){ dc->fixAlpha, dc->fixAlpha, dc->fixAlpha, dc->fixAlpha });

        int sx0 = dc->scX0 * gsScale, sy0 = dc->scY0 * gsScale;
        int sx1 = dc->scX1 * gsScale, sy1 = dc->scY1 * gsScale;
        int maxW = (int)(curRt->lw * (u32)gsScale), maxH = (int)(curRt->lh * (u32)gsScale);
        if (sx0 < 0) sx0 = 0;
        if (sy0 < 0) sy0 = 0;
        if (sx1 > maxW) sx1 = maxW;
        if (sy1 > maxH) sy1 = maxH;
        if (sx1 <= sx0 || sy1 <= sy0) {
            continue;
        }
        SDL_Rect sc = { sx0, sy0, sx1 - sx0, sy1 - sy0 };
        SDL_SetGPUScissor(pass, &sc);

        SDL_GPUTexture *tex = s_WhiteTex;
        float texW = dc->texW, texH = dc->texH;
        if (dc->gsFlags & GS_TEXTURE) {
            if (dc->texIsRt) {
                if (needFeedbackCopy && s_FeedbackScratch) {
                    tex = s_FeedbackScratch;
                    texW = (float)curRt->lw;
                    texH = (float)curRt->lh;
                } else {
                    HwRT *srcRt = findRT(dc->texRtFbp, 0);
                    if (srcRt && srcRt->tex) {
                        tex = srcRt->tex;
                        texW = (float)srcRt->lw;
                        texH = (float)srcRt->lh;
                    }
                }
            } else if (dc->texCacheSlot != ~0u && s_TexCache[dc->texCacheSlot].gpuTex) {
                tex = s_TexCache[dc->texCacheSlot].gpuTex;
            }
        }
        SDL_GPUTextureSamplerBinding bind = { .texture = tex, .sampler = s_Samplers[dc->samplerIdx & 7] };
        SDL_BindGPUFragmentSamplers(pass, 0, &bind, 1);

        struct {
            u32 flags[4];
            float texSize[4];
            float texClamp[4];
        } fu = {
            .flags = { dc->gsFlags, dc->fragFlagsY, dc->fragFlagsZ, dc->fogcol },
            .texSize = { texW, texH, texW > 0.0f ? 1.0f / texW : 1.0f, texH > 0.0f ? 1.0f / texH : 1.0f },
            .texClamp = { dc->minu, dc->maxu, dc->minv, dc->maxv },
        };
        /* Exact PS2 AFAIL=FB_ONLY (afail==1) with depth write: two-pass so translucent hair/fur edges
         * do NOT pollute the depth buffer and punch holes through underlying hair/fur layers. */
        u32 ate = (dc->fragFlagsY >> 2u) & 1u;
        u32 atst = (dc->fragFlagsY >> 3u) & 7u;
        u32 afail = (dc->fragFlagsY >> 6u) & 3u;
        u32 zwrite = (dc->pipeKey >> 7u) & 1u;
        if (ate && afail == 1u && atst >= 2u && zwrite) {
            /* Pass 1: opaque passing pixels (writes color + depth) */
            fu.flags[1] = dc->fragFlagsY | (1u << 18u);
            SDL_PushGPUFragmentUniformData(commands, 0, &fu, sizeof(fu));
            SDL_DrawGPUPrimitives(pass, dc->vertCount, 1, dc->firstVert, 0);
            /* Pass 2: translucent failing pixels (writes color only, depth write disabled) */
            u32 noZKey = dc->pipeKey & ~(1u << 7u);
            SDL_BindGPUGraphicsPipeline(pass, getPipeline(noZKey));
            curPipeKey = noZKey;
            fu.flags[1] = dc->fragFlagsY | (2u << 18u);
            SDL_PushGPUFragmentUniformData(commands, 0, &fu, sizeof(fu));
            SDL_DrawGPUPrimitives(pass, dc->vertCount, 1, dc->firstVert, 0);
            s_HwStats.draws += 2;
            s_HwStats.verts += dc->vertCount * 2;
        } else {
            SDL_PushGPUFragmentUniformData(commands, 0, &fu, sizeof(fu));
            SDL_DrawGPUPrimitives(pass, dc->vertCount, 1, dc->firstVert, 0);
            s_HwStats.draws++;
            s_HwStats.verts += dc->vertCount;
        }

        /* Snapshot clean pre-HUD 3D scene right after the last depth-tested 3D draw call */
        if (last3dDraw >= 0 && (int)i == last3dDraw && curRt && curRt->tex) {
            u32 cw = curRt->lw * (u32)gsScale, ch = curRt->lh * (u32)gsScale;
            SDL_EndGPURenderPass(pass);
            pass = NULL;
            if (!curRt->clean3dTex) {
                SDL_GPUTextureCreateInfo ci = {
                    .type = SDL_GPU_TEXTURETYPE_2D,
                    .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                    .usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
                    .width = cw, .height = ch, .layer_count_or_depth = 1, .num_levels = 1,
                };
                curRt->clean3dTex = SDL_CreateGPUTexture(dev, &ci);
            }
            if (curRt->clean3dTex) {
                SDL_GPUBlitInfo blit = {
                    .source = { .texture = curRt->tex, .w = cw, .h = ch },
                    .destination = { .texture = curRt->clean3dTex, .w = cw, .h = ch },
                    .load_op = SDL_GPU_LOADOP_DONT_CARE,
                    .filter = SDL_GPU_FILTER_NEAREST,
                };
                SDL_BlitGPUTexture(commands, &blit);
                curRt->hasClean3d = 1;
            }
        }
    }

    if (pass) {
        SDL_EndGPURenderPass(pass);
    }
    s_VertCount = 0;
    s_DrawCount = 0;
    s_PendingTexCount = 0;
    s_TexStagingSize = 0;
}

static void hwSubmitOnMain(void *unused)
{
    (void)unused;
    if (!s_DrawCount) {
        return;
    }
    SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(sdlDevice());
    if (!commands) {
        ffxFatal("hw: acquire cmd failed: %s", SDL_GetError());
    }
    hwRecord(commands);
    hwSendCommands(commands, 0);
}

/* ---- FfxRenderer callbacks ---- */

static void hwOpenOnMain(void *arg)
{
    const char **error = arg;
    SDL_GPUDevice *dev = sdlDevice();

    if (!dev) {
        *error = sdlDeviceError();
        return;
    }
    gpuEnsurePostPipelines();
    if (!s_VertShader) {
        SDL_GPUShaderCreateInfo vi = { .stage = SDL_GPU_SHADERSTAGE_VERTEX, .num_uniform_buffers = 1 };
        gpuShaderCode(&vi, hw_vert_spv, sizeof(hw_vert_spv), hw_vert_msl, hw_vert_hlsl, "vs_5_1");
        if (vi.code) {
            s_VertShader = SDL_CreateGPUShader(dev, &vi);
            gpuFreeCode(&vi);
        }
    }
    if (!s_FragShader) {
        SDL_GPUShaderCreateInfo fi = { .stage = SDL_GPU_SHADERSTAGE_FRAGMENT, .num_samplers = 1, .num_uniform_buffers = 1 };
        gpuShaderCode(&fi, hw_frag_spv, sizeof(hw_frag_spv), hw_frag_msl, hw_frag_hlsl, "ps_5_1");
        if (fi.code) {
            s_FragShader = SDL_CreateGPUShader(dev, &fi);
            gpuFreeCode(&fi);
        }
    }
    if (!s_VertShader || !s_FragShader) {
        *error = "hw shader compilation failed";
        return;
    }
    if (!s_WhiteTex) {
        SDL_GPUTextureCreateInfo wi = {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = 1, .height = 1, .layer_count_or_depth = 1, .num_levels = 1,
        };
        s_WhiteTex = SDL_CreateGPUTexture(dev, &wi);
        SDL_GPUTransferBufferCreateInfo ti = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD, .size = 4 };
        SDL_GPUTransferBuffer *tb = SDL_CreateGPUTransferBuffer(dev, &ti);
        u32 white = 0xFFFFFFFFu;
        memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), &white, 4);
        SDL_UnmapGPUTransferBuffer(dev, tb);
        SDL_GPUCommandBuffer *cmd = SDL_AcquireGPUCommandBuffer(dev);
        SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(cmd);
        SDL_GPUTextureTransferInfo from = { .transfer_buffer = tb, .offset = 0 };
        SDL_GPUTextureRegion to = { .texture = s_WhiteTex, .w = 1, .h = 1, .d = 1 };
        SDL_UploadToGPUTexture(cp, &from, &to, false);
        SDL_EndGPUCopyPass(cp);
        SDL_SubmitGPUCommandBuffer(cmd);
        SDL_ReleaseGPUTransferBuffer(dev, tb);
    }
    ensureSamplers();
    memset(&s_DrawnPages, 0, sizeof(s_DrawnPages));
    memset(&s_CpuDirtyPages, 0, sizeof(s_CpuDirtyPages));
    for (int i = 0; i < MAX_RTS; i++) {
        s_RTs[i].drawn = 0;
        s_RTs[i].cleared = 0;
    }
    for (int i = 0; i < MAX_DEPTHS; i++) {
        s_Depths[i].cleared = 0;
    }
}

static const char *hwOpen(void)
{
    const char *error = NULL;
    if (!sdlRunning()) {
        return "the program was not started with a window or this renderer";
    }
    sdlCall(hwOpenOnMain, &error);
    s_HwOpen = !error;
    return error;
}

static void hwClose(void)
{
    if (s_DrawCount) {
        sdlCall(hwSubmitOnMain, NULL);
    }
    s_HwOpen = 0;
}

int hwGpuIsOpen(void)
{
    return s_HwOpen;
}

static u32 packRgba(const u8 rgba[4])
{
    return (u32)rgba[0] | ((u32)rgba[1] << 8) | ((u32)rgba[2] << 16) | ((u32)rgba[3] << 24);
}

static void hwDrawVertices(const GsState *s, const u32 *palette, u32 paletteKey, int kind, const void *vertsPtr, int gouraud, const void *windowPtr)
{
    const GsVertex *v = (const GsVertex *)vertsPtr;
    const GsWindow *win = (const GsWindow *)windowPtr;
    (void)paletteKey;

    double zMax = s->zpsm == PSMZ32 ? 4294967295.0 : s->zpsm == PSMZ24 ? 16777215.0 : 65535.0;
    float texW = (float)(1u << s->tw);
    float texH = (float)(1u << s->th);
    int fixedUv = (s->flags & GS_FIXED_UV) != 0;

    /* Prepare up to 6 vertices for this primitive */
    HwVertex tmp[6];
    u32 nVerts = 0;

#define MAKE_V(dst, srcV, colorV) do { \
    (dst).x = (float)((srcV).x - win->ofx) * (1.0f / 16.0f); \
    (dst).y = (float)((srcV).y - win->ofy) * (1.0f / 16.0f); \
    double zn = (double)(colorV).z / zMax; \
    (dst).z = zn > 1.0 ? 1.0f : zn < 0.0 ? 0.0f : (float)zn; \
    if (fixedUv) { \
        (dst).q = 1.0f; \
        (dst).u = (float)(srcV).u * (1.0f / 16.0f); \
        (dst).v = (float)(srcV).v * (1.0f / 16.0f); \
    } else { \
        (dst).q = (srcV).q; \
        (dst).u = (srcV).s * texW; \
        (dst).v = (srcV).t * texH; \
    } \
    (dst).fog = (float)(colorV).fog * (1.0f / 255.0f); \
    (dst).pad = 0.0f; \
    (dst).rgba = packRgba((colorV).rgba); \
} while (0)

    if (kind == GS_TRIANGLE) {
        MAKE_V(tmp[0], v[0], gouraud ? v[0] : v[2]);
        MAKE_V(tmp[1], v[1], gouraud ? v[1] : v[2]);
        MAKE_V(tmp[2], v[2], v[2]);
        /* Depth comes from each vertex even for flat shading (clamped to [0, 1]) */
        double z0 = (double)v[0].z / zMax, z1 = (double)v[1].z / zMax;
        tmp[0].z = z0 > 1.0 ? 1.0f : z0 < 0.0 ? 0.0f : (float)z0;
        tmp[1].z = z1 > 1.0 ? 1.0f : z1 < 0.0 ? 0.0f : (float)z1;
        tmp[0].fog = (float)v[0].fog * (1.0f / 255.0f);
        tmp[1].fog = (float)v[1].fog * (1.0f / 255.0f);
        nVerts = 3;
    } else if (kind == GS_SPRITE) {
        HwVertex a, b;
        MAKE_V(a, v[0], v[1]);
        MAKE_V(b, v[1], v[1]);
        HwVertex tr = a; tr.x = b.x; tr.u = b.u;
        HwVertex bl = a; bl.y = b.y; bl.v = b.v;
        tmp[0] = a;  tmp[1] = tr; tmp[2] = bl;
        tmp[3] = tr; tmp[4] = b;  tmp[5] = bl;
        nVerts = 6;
    } else if (kind == GS_LINE) {
        HwVertex a, b;
        MAKE_V(a, v[0], gouraud ? v[0] : v[1]);
        MAKE_V(b, v[1], v[1]);
        double z0 = (double)v[0].z / zMax;
        a.z = z0 > 1.0 ? 1.0f : z0 < 0.0 ? 0.0f : (float)z0;
        float dx = b.x - a.x, dy = b.y - a.y;
        float len = sqrtf(dx * dx + dy * dy);
        float nx = len > 1e-4f ? (-dy / len) * 0.5f : 0.0f;
        float ny = len > 1e-4f ? (dx / len) * 0.5f : 0.5f;
        HwVertex a0 = a, a1 = a, b0 = b, b1 = b;
        a0.x += nx; a0.y += ny; a1.x -= nx; a1.y -= ny;
        b0.x += nx; b0.y += ny; b1.x -= nx; b1.y -= ny;
        tmp[0] = a0; tmp[1] = b0; tmp[2] = a1;
        tmp[3] = b0; tmp[4] = b1; tmp[5] = a1;
        nVerts = 6;
    } else { /* GS_POINT */
        HwVertex a;
        MAKE_V(a, v[0], v[0]);
        HwVertex v0 = a, v1 = a, v2 = a, v3 = a;
        v0.x -= 0.5f; v0.y -= 0.5f;
        v1.x += 0.5f; v1.y -= 0.5f;
        v2.x -= 0.5f; v2.y += 0.5f;
        v3.x += 0.5f; v3.y += 0.5f;
        tmp[0] = v0; tmp[1] = v1; tmp[2] = v2;
        tmp[3] = v1; tmp[4] = v3; tmp[5] = v2;
        nVerts = 6;
    }
#undef MAKE_V

    /* Fast path: if this primitive has the exact same GsState, palette, scissor, and writeGen
     * as the previous non-feedback draw call, just append vertices directly! */
    static GsState s_CachedState;
    static u32 s_CachedPal[256];
    static int s_CachedHasPal;
    static u32 s_CachedWriteGen, s_CachedRtGen;
    u8 isFeedback = (s->flags & GS_FEEDBACK) != 0;
    int palBytes = (s->flags & GS_INDEXED) ? ((s->tpsm == PSMT8 || s->tpsm == PSMT8H) ? 1024 : 64) : 0;

    if (s_DrawCount > 0 && !isFeedback &&
        s_CachedWriteGen == s_GsWriteGen && s_CachedRtGen == s_RtGen &&
        s_CachedHasPal == (palette != NULL && palBytes > 0) &&
        memcmp(s, &s_CachedState, sizeof(GsState)) == 0 &&
        (!s_CachedHasPal || memcmp(palette, s_CachedPal, (size_t)palBytes) == 0)) {
        HwDrawCall *prev = &s_Draws[s_DrawCount - 1];
        if (!prev->isFeedback &&
            prev->scX0 == win->x0 && prev->scY0 == win->y0 && prev->scX1 == win->x1 && prev->scY1 == win->y1) {
            s_Verts = growArray(s_Verts, &s_VertRoom, s_VertCount + nVerts, sizeof(*s_Verts));
            memcpy(s_Verts + s_VertCount, tmp, nVerts * sizeof(HwVertex));
            s_VertCount += nVerts;
            prev->vertCount += nVerts;
            return;
        }
    }

    /* Track XYOFFSET for 3D ray-traced primary ray alignment */
    if (s->fbw >= 8 && win->ofx > 0 && win->ofy > 0) {
        s_LastOfx = (float)win->ofx * (1.0f / 16.0f);
        s_LastOfy = (float)win->ofy * (1.0f / 16.0f);
    }
    /* Track drawn pages so loadClut/readBack know about HW targets */
    GsPages framePages = { 0 };
    gsPagesOf(&framePages, s->fpsm, s->fbp, s->fbw, 0, 0, s->fbw * 64, 512);
    for (int i = 0; i < GS_PAGES / 64; i++) {
        s_DrawnPages.bits[i] |= framePages.bits[i];
        s_CpuDirtyPages.bits[i] &= ~framePages.bits[i];
    }

    /* Compute pipeline key and fragment flags */
    u32 ate = s->test & 1u;
    u32 atst = (s->test >> 1) & 7u;
    u32 aref = (s->test >> 4) & 255u;
    u32 afail = (s->test >> 12) & 3u;
    u32 zte = (s->test >> 16) & 1u;
    u32 ztst = zte ? ((s->test >> 17) & 3u) : 1u; /* 1 = ALWAYS */
    u32 zwrite = (zte && (s->flags & GS_Z_WRITE)) ? 1u : 0u;
    u32 colorMask = 0;
    if ((s->fbmsk & 0x000000FFu) != 0x000000FFu) colorMask |= SDL_GPU_COLORCOMPONENT_R;
    if ((s->fbmsk & 0x0000FF00u) != 0x0000FF00u) colorMask |= SDL_GPU_COLORCOMPONENT_G;
    if ((s->fbmsk & 0x00FF0000u) != 0x00FF0000u) colorMask |= SDL_GPU_COLORCOMPONENT_B;
    if (s->fpsm != PSMCT24 && (s->fbmsk & 0xFF000000u) != 0xFF000000u) colorMask |= SDL_GPU_COLORCOMPONENT_A;
    if (ate && atst == 0u) {
        if (afail == 1u) zwrite = 0u;      /* FB_ONLY: color only, no Z write */
        else if (afail == 2u) colorMask = 0u; /* ZB_ONLY: Z only, no color write */
    }
    u32 alphaMode = 0;
    u32 blendMode = (s->flags & GS_BLEND) ? classifyBlend(s->alpha, &alphaMode) : HW_BLEND_NONE;
    /* When hardware RT shadows are active, suppress the original PS2 circular blob shadow under
     * characters (untextured alpha=0x46 darken disc) to eliminate double shadows. */
    if ((ffxOptions.raytracing == RT_MODE_SHADOWS || ffxOptions.raytracing == RT_MODE_FULL) &&
        blendMode == HW_BLEND_DST_INV_SRC && !(s->flags & GS_TEXTURE) && ztst >= 2u && s->fbw >= 8) {
        return;
    }
    u32 pipeKey = blendMode | (ztst << 5) | (zwrite << 7) | (colorMask << 8);
    u32 fragFlagsY = (s->tfx & 3u) | (ate << 2) | (atst << 3) | (afail << 6) | (aref << 8) | (alphaMode << 16);
    u32 fragFlagsZ = (s->wms & 3u) | ((s->wmt & 3u) << 2);
    float fixAlpha = (float)s->fix * (1.0f / 128.0f);
    if (fixAlpha > 1.0f) fixAlpha = 1.0f;

    /* Resolve texture */
    u8 texIsRt = 0;
    u32 texRtFbp = 0;
    u32 texSlot = ~0u;

    if (s->flags & GS_TEXTURE) {
        /* A color render target is never an indexed texture (PSMT8H/4HL/4HH share upper byte of 24-bit FBs). */
        HwRT *rt = !(s->flags & GS_INDEXED) ? findRT(s->tbp0, 0) : NULL;
        if (rt && rt->drawn) {
            texIsRt = 1;
            texRtFbp = rt->fbp;
            fragFlagsZ |= 16u;
        } else {
            u64 palHash = (s->flags & GS_INDEXED) ? hashPalette(palette, s->tpsm) : 0;
            const Texture *img = textureBound(s);
            if (!img) img = textureView(s);
            if (img) {
                int useHd = (img->hdPixels && img->hdWidth && img->hdHeight);
                u64 key = img->serial * 0x9E3779B97F4A7C15ull ^ (palHash * 0xBF58476D1CE4E5B9ull) ^ (useHd ? 1ull : 0ull);
                key ^= ((u64)s->ta0 << 40) ^ ((u64)s->ta1 << 48) ^ ((u64)((s->flags & GS_AEM) != 0) << 56);
                int hit = 0;
                texSlot = findOrAllocTexSlot(key, &hit);
                if (hit) {
                    s_HwStats.texHits++;
                } else if (useHd) {
                    u8 *dst = allocTexStaging(texSlot, img->hdWidth, img->hdHeight);
                    memcpy(dst, img->hdPixels, (size_t)img->hdWidth * img->hdHeight * 4);
                } else {
                    u32 *dst = (u32 *)allocTexStaging(texSlot, img->width, img->height);
                    decodeLinearImage(dst, img, s, palette);
                }
            } else {
                u32 tw = 1u << s->tw, th = 1u << s->th;
                if (tw > 1024) tw = 1024;
                if (th > 1024) th = 1024;
                GsPages tp = { 0 };
                gsTexturePages(s, &tp);
                u32 pgen = 0;
                for (u32 w = 0; w < GS_PAGES / 64; w++) {
                    u64 bits = tp.bits[w];
                    while (bits) {
                        u32 b = (u32)__builtin_ctzll(bits);
                        u32 g = s_PageGen[w * 64 + b];
                        if (g > pgen) pgen = g;
                        bits &= bits - 1;
                    }
                }
                u64 meta[4] = {
                    ((u64)s->tbp0 << 32) | ((u64)s->tbw0 << 16) | s->tpsm,
                    ((u64)tw << 32) | th,
                    palHash,
                    ((u64)pgen << 16) | ((u64)s->ta0 << 8) | s->ta1,
                };
                u64 key = fnv64(meta, sizeof(meta), 0x84222325CBF29CE4ull);
                int hit = 0;
                texSlot = findOrAllocTexSlot(key, &hit);
                if (hit) {
                    s_HwStats.texHits++;
                } else {
                    u32 *dst = (u32 *)allocTexStaging(texSlot, tw, th);
                    decodeGsMemoryTexture(dst, s, palette, tw, th);
                }
            }
        }
    }

    int lin = ((s->flags & GS_MAG_LINEAR) != 0) || (s->mmin >= 1);
    u8 samplerIdx = (u8)((lin ? 1 : 0) | (s->wms == 0 ? 2 : 0) | (s->wmt == 0 ? 4 : 0));

    /* Append vertices */
    s_Verts = growArray(s_Verts, &s_VertRoom, s_VertCount + nVerts, sizeof(*s_Verts));
    u32 firstVert = s_VertCount;
    memcpy(s_Verts + firstVert, tmp, nVerts * sizeof(HwVertex));
    s_VertCount += nVerts;

    /* Coalesce with previous draw call if all state matches and not feedback */
    if (s_DrawCount > 0 && !isFeedback) {
        HwDrawCall *prev = &s_Draws[s_DrawCount - 1];
        if (!prev->isFeedback &&
            prev->fbp == s->fbp && prev->fbw == s->fbw && prev->zbp == s->zbp &&
            prev->scX0 == win->x0 && prev->scY0 == win->y0 && prev->scX1 == win->x1 && prev->scY1 == win->y1 &&
            prev->pipeKey == pipeKey && prev->gsFlags == s->flags &&
            prev->fragFlagsY == fragFlagsY && prev->fragFlagsZ == fragFlagsZ &&
            prev->fogcol == s->fogcol && prev->fixAlpha == fixAlpha &&
            prev->samplerIdx == samplerIdx && prev->texIsRt == texIsRt &&
            prev->texRtFbp == texRtFbp && prev->texCacheSlot == texSlot &&
            prev->texW == texW && prev->texH == texH &&
            prev->minu == (float)s->minu && prev->maxu == (float)s->maxu &&
            prev->minv == (float)s->minv && prev->maxv == (float)s->maxv) {
            prev->vertCount += nVerts;
            return;
        }
    }

    s_Draws = growArray(s_Draws, &s_DrawRoom, s_DrawCount + 1, sizeof(*s_Draws));
    HwDrawCall *dc = &s_Draws[s_DrawCount++];
    dc->firstVert = firstVert;
    dc->vertCount = nVerts;
    dc->fbp = s->fbp;
    dc->fbw = s->fbw;
    dc->fpsm = s->fpsm;
    dc->zbp = s->zbp;
    dc->zpsm = s->zpsm;
    dc->scX0 = win->x0;
    dc->scY0 = win->y0;
    dc->scX1 = win->x1;
    dc->scY1 = win->y1;
    dc->pipeKey = pipeKey;
    dc->gsFlags = s->flags;
    dc->fragFlagsY = fragFlagsY;
    dc->fragFlagsZ = fragFlagsZ;
    dc->fogcol = s->fogcol;
    dc->fixAlpha = fixAlpha;
    dc->texW = texW;
    dc->texH = texH;
    dc->minu = (float)s->minu;
    dc->maxu = (float)s->maxu;
    dc->minv = (float)s->minv;
    dc->maxv = (float)s->maxv;
    dc->samplerIdx = samplerIdx;
    dc->isFeedback = isFeedback;
    dc->texIsRt = texIsRt;
    dc->texRtFbp = texRtFbp;
    dc->texCacheSlot = texSlot;
    s_CachedState = *s;
    s_CachedHasPal = (palette != NULL && palBytes > 0);
    if (s_CachedHasPal) {
        memcpy(s_CachedPal, palette, (size_t)palBytes);
    }
    s_CachedWriteGen = s_GsWriteGen;
    s_CachedRtGen = s_RtGen;
}

static void hwDrawPrims(const GsState *states, u32 stateCount, const u32 (*palettes)[256], u32 paletteCount, const GsPrim *prims, u32 count)
{
    /* Unused when drawVertices is active; kept non-NULL to satisfy FfxRenderer contract */
    (void)states; (void)stateCount; (void)palettes; (void)paletteCount; (void)prims; (void)count;
}

static void hwWritten(const FfxBlockWrite *blocks, u32 count)
{
    s_GsWriteGen++;
    for (u32 i = 0; i < count; i++) {
        u32 page = blocks[i].block / 32;
        u64 bit = 1ull << (page % 64);
        s_PageGen[page] = s_GsWriteGen;
        s_CpuDirtyPages.bits[page / 64] |= bit;
        s_DrawnPages.bits[page / 64] &= ~bit;
    }
    /* Mark any RT whose base page was overwritten by CPU DMA as needing upload */
    for (int r = 0; r < MAX_RTS; r++) {
        if (s_RTs[r].valid) {
            u32 basePage = s_RTs[r].fbp / 32u;
            for (u32 i = 0; i < count; i++) {
                if (blocks[i].block / 32u == basePage) {
                    s_RTs[r].drawn = 0;
                    s_RTs[r].cpuDirty = 1;
                    s_RTs[r].hasClean3d = 0;
                    break;
                }
            }
        }
    }
}

static void hwImagePages(u32 first, u32 count)
{
    s_GsWriteGen++;
    for (u32 page = first; page < first + count; page++) {
        u64 bit = 1ull << (page % 64);
        s_PageGen[page] = s_GsWriteGen;
        s_CpuDirtyPages.bits[page / 64] |= bit;
        s_DrawnPages.bits[page / 64] &= ~bit;
    }
    for (int r = 0; r < MAX_RTS; r++) {
        if (s_RTs[r].valid) {
            u32 basePage = s_RTs[r].fbp / 32u;
            if (basePage >= first && basePage < first + count) {
                s_RTs[r].drawn = 0;
                s_RTs[r].cpuDirty = 1;
                s_RTs[r].hasClean3d = 0;
            }
        }
    }
}

static void hwRead(const u64 *pages)
{
    (void)pages;
    if (s_DrawCount) {
        sdlCall(hwSubmitOnMain, NULL);
    }
}

static SDL_GPUGraphicsPipeline *ensureRtCompPipe(SDL_GPUDevice *dev)
{
    if (s_RtCompPipe) {
        return s_RtCompPipe;
    }
    SDL_GPUShaderCreateInfo vi = { .stage = SDL_GPU_SHADERSTAGE_VERTEX };
    SDL_GPUShaderCreateInfo fi = { .stage = SDL_GPU_SHADERSTAGE_FRAGMENT, .num_samplers = 4, .num_uniform_buffers = 1 };
    gpuShaderCode(&vi, rt_comp_v_spv, sizeof(rt_comp_v_spv), rt_comp_v_msl, rt_comp_v_hlsl, "vs_5_1");
    gpuShaderCode(&fi, rt_comp_f_spv, sizeof(rt_comp_f_spv), rt_comp_f_msl, rt_comp_f_hlsl, "ps_5_1");
    SDL_GPUShader *vs = vi.code ? SDL_CreateGPUShader(dev, &vi) : NULL;
    SDL_GPUShader *fs = fi.code ? SDL_CreateGPUShader(dev, &fi) : NULL;
    gpuFreeCode(&vi);
    gpuFreeCode(&fi);
    if (!vs || !fs) {
        if (vs) SDL_ReleaseGPUShader(dev, vs);
        if (fs) SDL_ReleaseGPUShader(dev, fs);
        return NULL;
    }
    SDL_GPUColorTargetDescription cd = { .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM };
    SDL_GPUGraphicsPipelineCreateInfo pi = {
        .vertex_shader = vs,
        .fragment_shader = fs,
        .primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        .target_info = { .color_target_descriptions = &cd, .num_color_targets = 1 },
    };
    s_RtCompPipe = SDL_CreateGPUGraphicsPipeline(dev, &pi);
    SDL_ReleaseGPUShader(dev, vs);
    SDL_ReleaseGPUShader(dev, fs);
    return s_RtCompPipe;
}

static SDL_GPUTexture *applyHardwareRayTracing(SDL_GPUCommandBuffer *commands, SDL_GPUDevice *dev,
                                               SDL_GPUTexture *baseTex, SDL_GPUTexture *clean3dTex,
                                               u32 outW, u32 outH, u32 dx, u32 dy, u32 dispW, u32 dispH)
{
    if (ffxOptions.raytracing <= RT_MODE_OFF) {
        return baseTex;
    }
    const Scene3dFrame *scene = scene3dGetFrame();
    if (!scene || !scene->hasProj || scene->triCount == 0) {
        return baseTex;
    }
    u32 rtW = dispW, rtH = dispH;
    u32 sBytes = rtW * rtH * 4u;
    u32 rBytes = rtW * rtH * 4u * (u32)sizeof(float);
    static unsigned int s_LastTracedFrame = ~0u;
    static int s_LastTracedMode = -1;
    static u32 s_LastTracedW, s_LastTracedH;
    int needTrace = (s_LastTracedFrame != ffxFrameCount || s_LastTracedMode != ffxOptions.raytracing ||
                     s_LastTracedW != rtW || s_LastTracedH != rtH || !s_RtShadowTex || !s_RtReflTex);

    if (needTrace) {
        if (sBytes > s_RtCpuCap) {
            s_RtShadowCpu = realloc(s_RtShadowCpu, sBytes);
            s_RtReflCpu = realloc(s_RtReflCpu, rBytes);
            s_RtCpuCap = sBytes;
        }
        if (!rtTraceFrame(scene, (int)rtW, (int)rtH,
                          s_LastOfx + (float)dx, s_LastOfy + (float)dy,
                          (float)dispW, (float)dispH, ffxOptions.raytracing,
                          s_RtShadowCpu, s_RtReflCpu)) {
            return baseTex;
        }
        s_LastTracedFrame = ffxFrameCount;
        s_LastTracedMode = ffxOptions.raytracing;
        s_LastTracedW = rtW;
        s_LastTracedH = rtH;
    }
    SDL_GPUGraphicsPipeline *pipe = ensureRtCompPipe(dev);
    if (!pipe) {
        return baseTex;
    }
    if (!s_RtShadowTex || s_RtTexW != rtW || s_RtTexH != rtH) {
        if (s_RtShadowTex) SDL_ReleaseGPUTexture(dev, s_RtShadowTex);
        if (s_RtReflTex) SDL_ReleaseGPUTexture(dev, s_RtReflTex);
        SDL_GPUTextureCreateInfo ti = {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
            .width = rtW, .height = rtH, .layer_count_or_depth = 1, .num_levels = 1,
        };
        SDL_GPUTextureCreateInfo ri = ti;
        ri.format = SDL_GPU_TEXTUREFORMAT_R32G32B32A32_FLOAT;
        s_RtShadowTex = SDL_CreateGPUTexture(dev, &ti);
        s_RtReflTex = SDL_CreateGPUTexture(dev, &ri);
        s_RtTexW = rtW;
        s_RtTexH = rtH;
        needTrace = 1;
    }
    u32 texW = (u32)(FFX_PICTURE_WIDTH * gsScale), texH = (u32)(FFX_PICTURE_HEIGHT * gsScale);
    if (!s_RtOutTex || s_RtOutW != texW || s_RtOutH != texH) {
        if (s_RtOutTex) SDL_ReleaseGPUTexture(dev, s_RtOutTex);
        SDL_GPUTextureCreateInfo oi = {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
            .width = texW, .height = texH, .layer_count_or_depth = 1, .num_levels = 1,
        };
        s_RtOutTex = SDL_CreateGPUTexture(dev, &oi);
        s_RtOutW = texW;
        s_RtOutH = texH;
    }
    if (needTrace) {
        if (sBytes + rBytes > s_RtUploadSize) {
            if (s_RtUploadTb) SDL_ReleaseGPUTransferBuffer(dev, s_RtUploadTb);
            SDL_GPUTransferBufferCreateInfo tbi = {
                .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
                .size = sBytes + rBytes,
            };
            s_RtUploadTb = SDL_CreateGPUTransferBuffer(dev, &tbi);
            s_RtUploadSize = sBytes + rBytes;
        }
        u8 *map = SDL_MapGPUTransferBuffer(dev, s_RtUploadTb, true);
        memcpy(map, s_RtShadowCpu, sBytes);
        memcpy(map + sBytes, s_RtReflCpu, rBytes);
        SDL_UnmapGPUTransferBuffer(dev, s_RtUploadTb);

        SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(commands);
        SDL_GPUTextureTransferInfo from0 = { .transfer_buffer = s_RtUploadTb, .offset = 0 };
        SDL_GPUTextureTransferInfo from1 = { .transfer_buffer = s_RtUploadTb, .offset = sBytes };
        SDL_GPUTextureRegion to0 = { .texture = s_RtShadowTex, .w = rtW, .h = rtH, .d = 1 };
        SDL_GPUTextureRegion to1 = { .texture = s_RtReflTex, .w = rtW, .h = rtH, .d = 1 };
        SDL_UploadToGPUTexture(cp, &from0, &to0, true);
        SDL_UploadToGPUTexture(cp, &from1, &to1, true);
        SDL_EndGPUCopyPass(cp);
    }

    SDL_GPUColorTargetInfo target = {
        .texture = s_RtOutTex,
        .load_op = SDL_GPU_LOADOP_DONT_CARE,
        .store_op = SDL_GPU_STOREOP_STORE,
    };
    SDL_GPURenderPass *rp = SDL_BeginGPURenderPass(commands, &target, 1, NULL);
    SDL_GPUViewport vp = { 0, 0, (float)outW, (float)outH, 0.0f, 1.0f };
    SDL_SetGPUViewport(rp, &vp);
    SDL_BindGPUGraphicsPipeline(rp, pipe);
    float uvScale[4] = { (float)outW / (float)texW, (float)outH / (float)texH, 1.0f / (float)rtW, 1.0f / (float)rtH };
    SDL_PushGPUFragmentUniformData(commands, 0, uvScale, sizeof(uvScale));
    SDL_GPUTextureSamplerBinding binds[4] = {
        { .texture = baseTex, .sampler = s_Samplers[0] },
        { .texture = s_RtShadowTex, .sampler = s_Samplers[0] },
        { .texture = s_RtReflTex, .sampler = s_Samplers[0] },
        { .texture = clean3dTex ? clean3dTex : baseTex, .sampler = s_Samplers[1] },
    };
    SDL_BindGPUFragmentSamplers(rp, 0, binds, 4);
    SDL_DrawGPUPrimitives(rp, 3, 1, 0, 0);
    SDL_EndGPURenderPass(rp);
    return s_RtOutTex;
}

SDL_GPUTexture *hwGpuDisplay(SDL_GPUCommandBuffer *commands, const FfxDisplayState *display, int *width, int *height)
{
    GsDisplay d;
    SDL_GPUDevice *dev = sdlDevice();

    if (!s_HwOpen) {
        return NULL;
    }
    hwRecord(commands);
    s_HwStats.frames++;
    gsDescribeDisplay(&d, display);
    if (!d.width || !d.height) {
        return NULL;
    }
    u32 outW = (u32)(d.width * gsScale), outH = (u32)(d.height * gsScale);
    if (!s_DisplayTex || s_DisplayScale != gsScale) {
        if (s_DisplayTex) SDL_ReleaseGPUTexture(dev, s_DisplayTex);
        SDL_GPUTextureCreateInfo info = {
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
            .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
            .width = (u32)(FFX_PICTURE_WIDTH * gsScale),
            .height = (u32)(FFX_PICTURE_HEIGHT * gsScale),
            .layer_count_or_depth = 1,
            .num_levels = 1,
        };
        s_DisplayScale = gsScale;
        s_DisplayTex = SDL_CreateGPUTexture(dev, &info);
        if (!s_DisplayTex) {
            ffxFatal("hw: display tex failed: %s", SDL_GetError());
        }
    }

    /* Check which display circuit is active (circuit 2 is primary in FFX, fallback to circuit 1) */
    int en1 = (int)(display->pmode & 1u);
    int en2 = (int)((display->pmode >> 1) & 1u);
    u64 dispfb = en2 ? display->dispfb2 : (en1 ? display->dispfb1 : display->dispfb2);
    u32 fbp = (u32)((dispfb & 0x1FFu) * 32u);
    u32 dx = (u32)((dispfb >> 32) & 0x7FFu);
    u32 dy = (u32)((dispfb >> 43) & 0x7FFu);

    HwRT *rt = findRT(fbp, 0);
    if (rt && rt->drawn && rt->tex) {
        u32 sx = dx * (u32)gsScale, sy = dy * (u32)gsScale;
        u32 sw = outW, sh = outH;
        u32 maxW = rt->lw * (u32)gsScale, maxH = rt->lh * (u32)gsScale;
        if (sx + sw > maxW) sw = sx < maxW ? maxW - sx : 0;
        if (sy + sh > maxH) sh = sy < maxH ? maxH - sy : 0;
        if (sw > 0 && sh > 0) {
            SDL_GPUBlitInfo blit = {
                .source = { .texture = rt->tex, .x = sx, .y = sy, .w = sw, .h = sh },
                .destination = { .texture = s_DisplayTex, .x = 0, .y = 0, .w = outW, .h = outH },
                .load_op = SDL_GPU_LOADOP_CLEAR,
                .clear_color = { 0, 0, 0, 1 },
                .filter = SDL_GPU_FILTER_NEAREST,
            };
            SDL_BlitGPUTexture(commands, &blit);
        }
    } else {
        /* CPU-uploaded screen (FMV movie, SquareSoft logo, static bitmap): read via gsReadDisplay and upload */
        static u32 cpuPixels[FFX_PICTURE_WIDTH * FFX_PICTURE_HEIGHT];
        static SDL_GPUTransferBuffer *cpuTb;
        FfxPicture pic = { .pixels = cpuPixels, .stride = FFX_PICTURE_WIDTH };
        GsPages pages = { 0 };

        gsDisplayPages(&pages, &d);
        textureRestore(&pages);
        gsReadDisplay(display, &pic);
        if (pic.width > 0 && pic.height > 0) {
            if (!cpuTb) {
                SDL_GPUTransferBufferCreateInfo ti = {
                    .usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD,
                    .size = FFX_PICTURE_WIDTH * FFX_PICTURE_HEIGHT * 4,
                };
                cpuTb = SDL_CreateGPUTransferBuffer(dev, &ti);
            }
            static SDL_GPUTexture *cpuTex;
            if (!cpuTex) {
                SDL_GPUTextureCreateInfo ti = {
                    .type = SDL_GPU_TEXTURETYPE_2D,
                    .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                    .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER,
                    .width = FFX_PICTURE_WIDTH, .height = FFX_PICTURE_HEIGHT,
                    .layer_count_or_depth = 1, .num_levels = 1,
                };
                cpuTex = SDL_CreateGPUTexture(dev, &ti);
            }
            u8 *dst = SDL_MapGPUTransferBuffer(dev, cpuTb, true);
            for (int y = 0; y < pic.height; y++) {
                memcpy(dst + (size_t)y * (size_t)pic.width * 4, pic.pixels + (size_t)y * (size_t)pic.stride, (size_t)pic.width * 4);
            }
            SDL_UnmapGPUTransferBuffer(dev, cpuTb);
            SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(commands);
            SDL_GPUTextureTransferInfo from = { .transfer_buffer = cpuTb, .offset = 0 };
            SDL_GPUTextureRegion to = { .texture = cpuTex, .w = (u32)pic.width, .h = (u32)pic.height, .d = 1 };
            SDL_UploadToGPUTexture(cp, &from, &to, true);
            SDL_EndGPUCopyPass(cp);

            SDL_GPUBlitInfo blit = {
                .source = { .texture = cpuTex, .w = (u32)pic.width, .h = (u32)pic.height },
                .destination = { .texture = s_DisplayTex, .w = outW, .h = outH },
                .load_op = SDL_GPU_LOADOP_DONT_CARE,
                .filter = SDL_GPU_FILTER_LINEAR,
            };
            SDL_BlitGPUTexture(commands, &blit);
        }
    }

    SDL_GPUTexture *resultTex = s_DisplayTex;
    if (rt && rt->drawn && rt->hasClean3d && ffxOptions.raytracing > RT_MODE_OFF) {
        SDL_GPUTexture *cleanDisp = s_DisplayTex;
        if (rt->hasClean3d && rt->clean3dTex) {
            u32 texW = (u32)(FFX_PICTURE_WIDTH * gsScale), texH = (u32)(FFX_PICTURE_HEIGHT * gsScale);
            if (!s_RtCleanDispTex || s_RtCleanDispW != texW || s_RtCleanDispH != texH) {
                if (s_RtCleanDispTex) SDL_ReleaseGPUTexture(dev, s_RtCleanDispTex);
                SDL_GPUTextureCreateInfo ci = {
                    .type = SDL_GPU_TEXTURETYPE_2D,
                    .format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
                    .usage = SDL_GPU_TEXTUREUSAGE_SAMPLER | SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
                    .width = texW, .height = texH, .layer_count_or_depth = 1, .num_levels = 1,
                };
                s_RtCleanDispTex = SDL_CreateGPUTexture(dev, &ci);
                s_RtCleanDispW = texW;
                s_RtCleanDispH = texH;
            }
            u32 sx = dx * (u32)gsScale, sy = dy * (u32)gsScale;
            u32 sw = outW, sh = outH;
            u32 maxW = rt->lw * (u32)gsScale, maxH = rt->lh * (u32)gsScale;
            if (sx + sw > maxW) sw = sx < maxW ? maxW - sx : 0;
            if (sy + sh > maxH) sh = sy < maxH ? maxH - sy : 0;
            if (s_RtCleanDispTex && sw > 0 && sh > 0) {
                SDL_GPUBlitInfo blit = {
                    .source = { .texture = rt->clean3dTex, .x = sx, .y = sy, .w = sw, .h = sh },
                    .destination = { .texture = s_RtCleanDispTex, .x = 0, .y = 0, .w = outW, .h = outH },
                    .load_op = SDL_GPU_LOADOP_CLEAR,
                    .clear_color = { 0, 0, 0, 1 },
                    .filter = SDL_GPU_FILTER_NEAREST,
                };
                SDL_BlitGPUTexture(commands, &blit);
                cleanDisp = s_RtCleanDispTex;
            }
        }
        resultTex = applyHardwareRayTracing(commands, dev, s_DisplayTex, cleanDisp, outW, outH, dx, dy, (u32)d.width, (u32)d.height);
    }

    *width = (int)outW;
    *height = (int)outH;
    return resultTex;
}

static void hwShowOnMain(void *arg)
{
    static u32 *pixels;
    static SDL_GPUTransferBuffer *transfer;
    static int room;
    struct Show { const FfxDisplayState *display; FfxPicture *picture; } *show = arg;
    FfxPicture *p = show->picture;
    SDL_GPUDevice *dev = sdlDevice();
    SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUTexture *texture;
    int size;

    p->width = p->height = 0;
    texture = gpuDisplay(commands, show->display, &p->width, &p->height);
    size = p->width * p->height * 4;
    if (texture && size > 0) {
        if (size > room) {
            if (transfer) SDL_ReleaseGPUTransferBuffer(dev, transfer);
            SDL_GPUTransferBufferCreateInfo ti = { .usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD, .size = (u32)size };
            transfer = SDL_CreateGPUTransferBuffer(dev, &ti);
            pixels = realloc(pixels, (size_t)size);
            room = size;
            if (!pixels) ffxFatal("hw: out of memory");
        }
        SDL_GPUTextureRegion from = { .texture = texture, .w = (u32)p->width, .h = (u32)p->height, .d = 1 };
        SDL_GPUTextureTransferInfo to = { .transfer_buffer = transfer };
        SDL_GPUCopyPass *cp = SDL_BeginGPUCopyPass(commands);
        SDL_DownloadFromGPUTexture(cp, &from, &to);
        SDL_EndGPUCopyPass(cp);
    }
    hwSendCommands(commands, 1);
    if (texture && size > 0) {
        memcpy(pixels, SDL_MapGPUTransferBuffer(dev, transfer, false), (size_t)size);
        SDL_UnmapGPUTransferBuffer(dev, transfer);
        p->pixels = pixels;
        p->stride = p->width;
    }
}

static void hwShow(const FfxDisplayState *display, FfxPicture *picture)
{
    struct { const FfxDisplayState *display; FfxPicture *picture; } show = { display, picture };
    sdlCall(hwShowOnMain, &show);
}

static void hwVsync(void)
{
    if (!sdlWindowIsOpen()) {
        sdlCall(hwSubmitOnMain, NULL);
    }
}

static void hwReport(void)
{
    if (s_HwStats.draws || s_HwStats.frames) {
        fprintf(stderr, "ffx: HW GPU: %llu frames, %llu draw calls, %llu verts, %llu tex uploads (%llu cache hits), %llu feedbacks, %u pipelines\n",
                s_HwStats.frames, s_HwStats.draws, s_HwStats.verts, s_HwStats.texUploads, s_HwStats.texHits,
                s_HwStats.feedbacks, s_PipeCount);
    }
    RtStats rts;
    rtGetStats(&rts);
    if (rts.frames) {
        fprintf(stderr, "ffx: %s: %llu frames, avg %llu tris/frame, %llu rays traced (last %.2f ms)\n",
                rtBackendName(), rts.frames, rts.totalTris / rts.frames, rts.totalRays, rts.lastMs);
    }
}

const FfxRenderer ffxRendererHw = {
    "hw", "native hardware GPU renderer (Metal/Vulkan/D3D12)",
    hwOpen, hwClose, hwDrawPrims, hwWritten, hwRead, hwShow, hwVsync, hwReport, hwImagePages, s_DrawnPages.bits, hwDrawVertices,
};
