/* tu_323 0x2ae5f0-0x2af1d0: low; ~opp (config/tu_map.tsv) */
#include "common.h"
#include "ffx/dma_channel.h"
#include "ffx/gs_env.h"
#include "opp_vu0.h"
#include "ffx/platform_cd.h"
#include "ffx/op_trail.h"
#include "ffx/opus_operand.h"
#include "ffx/particle_work_ext.h"
#include "ffx/op_packed_resource.h"
#include "ffx/particle_vector.h"
#include "ffx/op_sif_ext.h"

#include "opp_anim.h"

typedef struct {
    u16 op;
    u16 rg;
    u16 ba;
} OppCmdRgba;

typedef struct {
    u8 value;
    u8 pad;
} OppChannelOperand;

/* Bits 12..15 select operands in RGBA order. Unselected channels take no space. */
typedef struct {
    u16 op;
    OppChannelOperand channels[0];
} OppCmdMaskedColor;

typedef struct {
    u16 op;
    u8 dst;
    u8 src;
} OppCmdCopy;

typedef struct {
    u16 op;
    s16 threshold;
    u16 jump;
} OppCmdRandomJump;

typedef struct {
    u16 op;
    s16 channel;
    u8 target;
    s8 step;
} OppCmdColorStep;

typedef struct {
    u16 op;
    s16 first;
    s16 count;
} OppCmdFrameRange;

/* Scripts select a field of AnimWork by its byte offset in the original structure, whose two pointers take 4 bytes each. */
static inline void *oppAnimField(AnimWork *w, int offset)
{
    enum { CONTROL = 2 * sizeof(u32), POSITION = CONTROL + 2 * sizeof(u32) };

    if (offset >= POSITION) {
        return (u8 *)&w->position + (offset - POSITION);
    }
    return (u8 *)&w->control + (offset - CONTROL);
}

u8 *opp_anmm_scale(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmd16 *p = (OppCmd16 *)pc;
    u16 v = p->arg;

    *(u16 *)oppAnimField(w, g_OppAnimChannelOffsetTable[(o->flags & 0x7000) >> 12]) = v;
    return pc + sizeof(*p);
}

static inline OppCmd16 *oppAddRandomScale(ScriptThread *o, OppCmd16 *p, AnimWork *w)
{
    uptr idx = o->flags & 0x7000;
    s16 *tbl = g_OppAnimChannelOffsetTable;
    s32 arg = p->arg;
    s64 r;
    s32 rv;
    u16 *dst;

    OPP_RANDOM_SCALED(r, arg);
    rv = r;
    idx >>= 11;
    rv = (s16)rv;
    {
        s32 off;
        OppCmd16 *p6 = p;
        OppCmd16 *ret;
        idx += (uptr)tbl;
        off = *(s16 *)idx;
        ret = p6 + 1;
        dst = oppAnimField(w, off);
        rv += *dst;
        *dst = rv;
        return ret;
    }
}

u8 *opp_anmm_scale_random(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmd16 *p = (OppCmd16 *)pc;
    return (u8 *)oppAddRandomScale(o, p, w);
}

u8 *opp_anmm_rgba(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmdRgba *p = (OppCmdRgba *)pc;
    if (o->flags & 0x1000) {
        w->velocity.parts.colorStep.half[0] = p->rg;
        w->velocity.parts.colorStep.half[1] = p->ba;
    } else {
        w->position.parts.color.half[0] = p->rg;
        w->position.parts.color.half[1] = p->ba;
    }
    return pc + sizeof(*p);
}

u8 *opp_anmm_fin(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    w->finishMode = (s16)o->flags >> 12;
    if (w->finishMode == 2) {
        w->finishArgs[0] = w->position.parts.xyz[0];
        w->finishArgs[1] = w->position.parts.xyz[1];
        w->finishArgs[2] = w->position.parts.xyz[2];
    }
    return pc + sizeof(u16);
}

u8 *opp_anmm_rgba2(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmdMaskedColor *cmd = (OppCmdMaskedColor *)pc;
    OppChannelOperand *p;
    u8 *q = w->position.parts.color.channel;
    u16 mask = 0x1000;
    int i;

    p = cmd->channels;
    for (i = 0; i < 4; i++) {
        if ((s16)o->flags & mask) {
            q[i] = p->value;
            p++;
        }
        mask <<= 1;
    }
    return (u8 *)p;
}

u8 *opp_anmm_sloop(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmd8 *p = (OppCmd8 *)pc;
    w->loopCount = p->arg;
    return pc + sizeof(*p);
}

u8 *opp_anmm_jloop(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmd16 *p = (OppCmd16 *)pc;
    if (--w->loopCount != 0) {
        return pc + p->arg;
    }
    return pc + sizeof(*p);
}

OppCmd16 *opp_anmm_scale_random_unused(ScriptThread *o, OpusPool *b, OppCmd16 *p, AnimWork *w)
{
    return oppAddRandomScale(o, p, w);
}

u8 *opp_anmm_branch_random(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmdRandomJump *p = (OppCmdRandomJump *)pc;
    s32 n256 = 0x100;
    s64 r;
    s32 lim;
    s32 rv;
    int off;

    OPP_RANDOM_SCALED(r, n256);
    rv = r;
    lim = p->threshold;
    off = sizeof(*p);
    if ((s16)rv < lim) {
        off = p->jump;
    }
    return pc + off;
}

u8 *opp_anmm_rgba3(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmdColorStep *p = (OppCmdColorStep *)pc;
    s16 off = p->channel;
    u8 target = p->target;
    s8 step = p->step;
    u8 *curp;
    int diff;

    *(off + w->velocity.parts.colorStep.delta) = step;
    if (step == 0) {
        step = 1;
    }
    curp = &w->position.parts.color.channel[off];
    if (step < 0) {
        step = -step;
    }
    diff = target - *curp;
    if (diff < 0) {
        diff = -diff;
    }
    o->yieldTicks = diff / (u8)step;
    return pc + sizeof(*p);
}

u8 *opp_anmm_gw_lf(ScriptThread *o, OpusPool *r, u8 *pc, AnimWork *w)
{
    OppCmdCopy *p = (OppCmdCopy *)pc;
    *(float *)oppAnimField(w, p->dst) = *OPUS_FLOAT_AT(opusSlotAt(r, w->subIndex), p->src);
    return pc + sizeof(*p);
}

u8 *opp_anmm_gw_bscale(ScriptThread *o, OpusPool *arg1, u8 *pc, AnimWork *w)
{
    OppCmdCopy *p = (OppCmdCopy *)pc;
    float *dst;
    float scale;
    u8 off = p->dst;

    MsGetChrScale(EE_GET(ScriptSub *, o->sub)->characterId, o->mC0[0]);
    scale = o->mC0[0][1];
    if (scale < 0.0f) {
        scale = -scale;
    }
    dst = oppAnimField(w, off);
    *dst *= scale;
    return pc + sizeof(*p);
}

u8 *opp_anmm_seq(ScriptThread *o, OpusPool *r, u8 *pc, AnimWork *w)
{
    OppCmdFrameRange *p = (OppCmdFrameRange *)pc;
    OppCmdFrameRange *t0 = p;
    int cnt;
    int base;
    sptr r2;
    u32 r3;
    ShapeAnimation *animation;

    cnt = t0->count;
    base = t0->first;
    animation = EE_GET(ShapeAnimation *, w->animation);
    if (cnt == -1) {
        r2 = (u16)animation->frameCount;
        r2 -= base;
        r2 <<= 16;
        cnt = (s32)r2 >> 16;
    }
    if (cnt != 0) {
        s32 res;
        OPP_RANDOM_COUNT(cnt);
        r3 = 0x3F800000;
        OPP_RANDOM_BELOW(res, r3);
        cnt = res;
        cnt = (s16)cnt;
    }
    r2 = 1;
    r3 = base + cnt;
    w->control.state.frameDelay = r2;
    r2 = (sptr)(t0 + 1);
    w->control.state.frame = r3;
    return (u8 *)r2;
}

u8 *opp_anmm_fin_en_bone5(ScriptThread *arg0, OpusPool *r, u8 *pc, AnimWork *w)
{
    OppCmd16 *p = (OppCmd16 *)pc;
    float parent_f;
    s16 *tbl;
    s16 count;
    s32 parent;
    s16 idx;
    ScriptSub *sub;

    tbl = (s16 *)(pc + p->arg);
    count = *tbl;
    sub = &EE_GET(ScriptSub *, r->slots.subs)[w->subIndex];
    idx = op_irandom_p(count);
    if (idx >= count) {
        idx = count - 1;
    }
    count = tbl[idx + 1];
    parent = (s16)Ch_ElemGetParent(owu_chr_hd[sub->characterId], count);
    parent_f = (float)((parent <= -1) ? 0 : parent);
    w->finishArgs[0] = (float)count;
    w->finishArgs[1] = parent_f;
    op_random_seed();
    w->finishArgs[2] = op_random_p(1.0f);
    w->finishMode = 4;
    return pc + sizeof(*p);
}

u8 *opp_anmm_fin_en_bone3x(ScriptThread *o, OpusPool *b, u8 *pc, AnimWork *w)
{
    OppCmd16 *p = (OppCmd16 *)pc;
    w->finishArgs[0] = p->arg;
    w->finishMode = 5;
    return pc + sizeof(*p);
}

float opus_cscale_get(int id, int flag);
float opus_cwidth_scale_get(int id, int v);

float opus_cscale_get(int id, int flag);
float opus_cwidth_scale_get(int id, int v);

u8 *opp_anmm_scale_cscale(ScriptThread *o, OpusPool *r, u8 *pc, AnimWork *w)
{
    OppCmdScaleRange *p = (OppCmdScaleRange *)pc;
    ScriptSub *sub = &EE_GET(ScriptSub *, r->slots.subs)[w->subIndex];
    int mode = o->flags & 0xE00;
    s16 *dst = oppAnimField(w, g_OppAnimChannelOffsetTable[(o->flags & 0x7000) >> 12]);
    s16 v = *dst;
    float f = v;

    switch (mode) {
    case 0:
        f *= opus_cscale_get(sub->characterId, o->inBattle);
        break;
    case 0x400:
        f *= opus_cwidth_scale_get(sub->characterId, o->inBattle);
        break;
    case 0x800:
        MsGetChrScale(sub->characterId, o->mC0[0]);
        f *= o->mC0[0][1];
        if (f < 0.0f) {
            f = -f;
        }
        break;
    }
    v = f;
    if (v < p->minimum) {
        v = p->minimum;
    }
    if (p->maximum < v) {
        v = p->maximum;
    }
    *dst = v;
    return pc + sizeof(*p);
}

u8 *opp_anmm_sword_attribute(ScriptThread *o, OpusPool *r, u8 *p, AnimWork *w)
{
    int i = opus_get_weapon_index_by_chrid(opusSlotAt(r, w->subIndex)->characterId);
    int v;

    if (!(o->flags & 0x1000)) {
        v = g_OpusHandlePool.weaponLevel[i] + 1;
        if (v >= 0x7F) {
            v = 0x7F;
        }
    } else {
        v = g_OpusHandlePool.weaponLevel[i] - 1;
        if (v <= 0) {
            v = 0;
        }
    }
    g_OpusHandlePool.weaponLevel[i] = v;
    return p + 2;
}

float opus_cwidth_scale_get(int id, int v);

u8 *opp_anmm_gw_wscale(ScriptThread *o, OpusPool *r, u8 *pc, AnimWork *w)
{
    OppCmd8 *p = (OppCmd8 *)pc;
    u8 ofs = p->arg;

    *(float *)oppAnimField(w, ofs) *= opus_cwidth_scale_get(opusSlotAt(r, w->subIndex)->characterId, o->inBattle);
    return pc + sizeof(*p);
}

/* The sprite writers share the payload. Only the standalone path supplies the DMA tag. */
typedef union {
    u32 bits[4];
    float f[4];
} OppStq;

typedef struct {
    s32 x, y;
    u32 z, f;
} OppXyzf;

typedef struct {
    /* 0x00 */ union { Qword tag; OpChain10 chain; } dma;
    /* 0x10 */ Qword setupTag;
    /* 0x20 */ GsAdPacket test;
    /* 0x30 */ GsAdPacket texa;
    /* 0x40 */ GsAdPacket clamp;
    /* 0x50 */ GsAdPacket tex0;
    /* 0x60 */ Qword alpha;
    /* 0x70 */ Qword spriteTag;
    /* 0x80 */ OppStq st0;
    /* 0x90 */ Qword rgbaq;
    /* 0xA0 */ OppXyzf xyz0;
    /* 0xB0 */ OppStq st1;
    /* 0xC0 */ OppXyzf xyz1;
    /* 0xD0 */ Qword restore;
} OppSpritePacket;

void op_packet_add_ot_after_ppp(OpChain10 *, int, int, int);

#define OPP_SEQ() (void)0
#define OPP_KEEP(x) (void)0

void opp_blur(ScriptThread *o, OpusPool *b)
{
    ScriptSub *t;
    GsEnvPacket *g = &g_GsEnvInitPacket;
    OppSpritePacket *p;
    u64 fl;
    u64 v0;
    u64 v1;
    u64 a0;
    u64 a1;
    u64 a2;
    s32 a3;
    u64 t0;
    u64 t1;
    u32 t2;
    s32 k13;
    u32 w0;
    u32 k42;
    u32 t3;
    float f0;
    float f1;
    float f2;

    v0 = g->frame.ad.data & 0x1FF;
    OPP_KEEP(v0);
    p = (OppSpritePacket *)EE_GET(u8 *, b->packetCursor);
    OPP_SEQ();
    fl = v0 & 0xFFFF;
    t = EE_GET(ScriptSub *, o->sub);
    if (fl == 0) {
        fl = 0xD00;
    } else {
        fl = 0;
    }
    v0 = 0x5000000000000001ULL;
    v1 = 0xEEEEEEEEEEULL;
    p->setupTag.ul64[0] = v0;
    a0 = 5;
    a1 = 8;
    a2 = 0x3000D;
    t0 = 0x47;
    OPP_SEQ();
    p->setupTag.ul64[1] = v1;
    p->clamp.data = a0;
    OPP_SEQ();
    k13 = 0xD;
    p->clamp.reg = a1;
    OPP_SEQ();
    a3 = *(s32 *)&t->params[0].xyz[1];
    VU0_FTOI0_INPLACE(a3);
    p->test.data = a2;
    OPP_SEQ();
    a3 = a3 * k13;
    p->test.reg = t0;
    OPP_SEQ();
    t1 = 0x3B;
    f0 = 1.0f;
    v1 = 0x264120000ULL;
    OPP_SEQ();
    v0 = t->data.draw.color.channel[3];
    v1 = fl | v1;
    p->texa.reg = t1;
    k42 = 0x42;
    OPP_KEEP(k42);
    p->texa.data = v0;
    t3 = 0x8000;
    f1 = 0.8125f;
    {
        s32 w;
        s32 x;
        s32 y;
        s32 xr;
        s32 yb;
        u32 c;
        u_long128 q;
        u_long128 e;

        w = *(s32 *)&t->params[0].xyz[0];
        VU0_FTOI0_INPLACE(w);
        {
        u8 alphaLow = t->data.draw.mode.alpha.low;
        w0 = alphaLow;
    }
        a1 = 6;
        f2 = 16.0f;
        w <<= 4;
        p->alpha.ui32[0] = w0;
        t2 = 0xF;
        t0 = 0x602B400000008001ULL;
        t1 = 0xE42412;
        w0 = t->data.draw.mode.alpha.high;
        p->st1.f[1] = f1;
        p->st1.f[2] = f0;
        p->st0.f[2] = f0;
        OPP_SEQ();
        p->st1.f[0] = f0;
        p->st0.bits[0] = 0;
        p->st0.bits[1] = 0;
        OPP_SEQ();
        p->alpha.ui32[1] = w0;
        OPP_SEQ();
        {
            float px = t->pos[0];
            float py = t->pos[1];
            px = px * f2;
            p->tex0.data = v1;
            py = py * f2;
            p->alpha.ui32[2] = k42;
            p->tex0.reg = a1;
            x = (s32)px;
            p->spriteTag.ul64[0] = t0;
            y = (s32)py;
            p->spriteTag.ul64[1] = t1;
        }
        OPP_SEQ();
        p->xyz1.z = t2;
        OPP_SEQ();
        x += t3;
        p->xyz0.z = t2;
        OPP_SEQ();
        y += t3;
        xr = x + w;
        yb = y + a3;
        x -= w;
        y -= a3;
        p->xyz0.x = x;
        p->xyz0.y = y;
        p->xyz1.x = xr;
        p->xyz1.y = yb;
        p->xyz0.f = 0;
        p->xyz1.f = 0;
        c = t->data.draw.color.word;
        MMI_EXPAND_U8X4(q, c);
        p->rgbaq.ul128 = q;
        e = g->test.quad;
        OPP_SEQ();
        {
            OpChain10 *pa = &p->dma.chain;
            int n;
            int z;
            OPP_KEEP(pa);
            n = sizeof(*p) / sizeof(Qword);
            OPP_KEEP(n);
            z = 0;
            OPP_KEEP(z);
            p->restore.ul128 = e;
            op_packet_add_ot_after_ppp(pa, n, z, 0);
        }
    }
    p++;
    b->packetCursor = EE_PUT((u8 *)p);
}


void *op_spr_alloc(int n);
int func_002DA610(int a, int b);
void op_spr_free(int n);

void opus_blur_path3(ScriptSub *a)
{
    ScriptSub *t = a;
    OppSpritePacket *p = (OppSpritePacket *)op_spr_alloc(sizeof(OppSpritePacket));
    GsEnvPacket *g;
    u64 fl;
    u64 v0;
    u64 v1;
    u64 a0;
    u64 a1;
    u64 a2;
    s32 a3;
    u64 t0;
    u64 t1;
    u32 t2;
    s32 k13;
    u32 w0;
    u32 k42;
    u32 t3;
    float f0;
    float f1;
    float f2;

    MIPS_HI(v1, g_GsEnvInitPacket); /* DEBT(FAKE) */
    MIPS_LO(g, v1, g_GsEnvInitPacket);
    v0 = g->frame.ad.data & 0x1FF;
    OPP_KEEP(v0);
    fl = v0 & 0xFFFF;
    if (fl != 0) {
        fl = 0;
    } else {
        fl = 0xD00;
    }
    v0 = 0x5000000000000001ULL;
    v1 = 0xEEEEEEEEEEULL;
    p->setupTag.ul64[0] = v0;
    a0 = 5;
    a1 = 8;
    a2 = 0x3000D;
    t0 = 0x47;
    OPP_SEQ();
    p->setupTag.ul64[1] = v1;
    p->clamp.data = a0;
    OPP_SEQ();
    k13 = 0xD;
    p->clamp.reg = a1;
    a3 = *(s32 *)&t->params[0].xyz[1];
    VU0_FTOI0_INPLACE(a3);
    p->test.data = a2;
    a3 = a3 * k13;
    p->test.reg = t0;
    t1 = 0x3B;
    f0 = 1.0f;
    v1 = 0x264120000ULL;
    v0 = t->data.draw.color.channel[3];
    OPP_SEQ();
    v1 = fl | v1;
    p->texa.reg = t1;
    k42 = 0x42;
    OPP_KEEP(k42);
    p->texa.data = v0;
    t3 = 0x8000;
    f1 = 0.8125f;
    a1 = 6;
    {
        u8 alphaLow = t->data.draw.mode.alpha.low;
        w0 = alphaLow;
    }
    {
        s32 w;
        s32 x;
        s32 y;
        s32 xr;
        s32 yb;
        u32 c;
        u_long128 q;
        u_long128 e;

        w = *(s32 *)&t->params[0].xyz[0];
        VU0_FTOI0_INPLACE(w);
        f2 = 16.0f;
        w <<= 4;
        p->alpha.ui32[0] = w0;
        t2 = 0xF;
        t0 = 0x602B400000008001ULL;
        t1 = 0xE42412;
        OPP_SEQ();
        w0 = t->data.draw.mode.alpha.high;
        p->st1.f[1] = f1;
        p->st1.f[2] = f0;
        p->st0.f[2] = f0;
        OPP_SEQ();
        p->st1.f[0] = f0;
        p->st0.bits[0] = 0;
        p->st0.bits[1] = 0;
        OPP_SEQ();
        p->alpha.ui32[1] = w0;
        {
            float px = t->pos[0];
            float py = t->pos[1];
            OPP_SEQ();
            px = px * f2;
            p->tex0.data = v1;
            py = py * f2;
            p->alpha.ui32[2] = k42;
            p->tex0.reg = a1;
            x = (s32)px;
            p->spriteTag.ul64[0] = t0;
            OPP_SEQ();
            y = (s32)py;
            p->spriteTag.ul64[1] = t1;
        }
        OPP_SEQ();
        p->xyz1.z = t2;
        OPP_SEQ();
        x += t3;
        p->xyz0.z = t2;
        OPP_SEQ();
        y += t3;
        xr = x + w;
        yb = y + a3;
        x -= w;
        y -= a3;
        p->xyz0.x = x;
        p->xyz0.y = y;
        p->xyz1.x = xr;
        p->xyz1.y = yb;
        p->xyz0.f = 0;
        p->xyz1.f = 0;
        c = t->data.draw.color.word;
        MMI_EXPAND_U8X4(q, c);
        p->rgbaq.ul128 = q;
        e = g->test.quad;
        OPP_SEQ();
        p->dma.tag.ul64[0] = 0x7000000D;
        OPP_SEQ();
        {
            int z = 0;
            OPP_KEEP(z);
            p->restore.ul128 = e;
            func_002DA610(z, 0);
        }
    }
    sceDmaSend(g_OpDmaGif, DMA_SCRATCHPAD_CHAIN(p));
    func_002DA610(0, 0);
    op_spr_free(sizeof(*p));
}
