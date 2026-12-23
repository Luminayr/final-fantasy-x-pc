/* tu_325 0x2b0fc0-0x2b1720: medium; ~opf (config/tu_map.tsv) */
#include "common.h"
#include "ffx/opus_operand.h"
#include "ffx/op_trail.h"
#include "ffx/op_packed_resource.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_work_ext.h"

#include "opf_vu0.h"


u16 *opf_normal(ScriptThread *thread, u16 *pc)
{
    u16 *ret;

    OPF_POS_FROM_PARAM(ret, EE_GET(ScriptSub *, thread->sub), pc);
    return ret;
}

extern float eff_sin_t[];
void op_rt_m(void *dst, void *m, void *rot, void *pos);
void op_apply_m_w1(void *dst, void *m, void *src);
void op_xyz_scale(float *dst, float *src, float s);

static inline u32 opfAngleBits(const ScriptSub *sub)
{
    union { float angle; u32 bits; } value;
    value.angle = sub->params[1].xyz[2];
    return value.bits;
}

static inline u16 *opfOrbit(ScriptThread *th, u16 *pc, int relativeHeight)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *origin = opus_no_get(&th->pool, sub, sub->motion.id[0]);
    u32 ang;
    float *sineTable;
    float radius;
    float height;
    float scale;
    float originX;
    float wave;
    float component;
    ScriptSub *center;
    u32 quarterTurn;

    ang = opfAngleBits(sub);
    VU0_FTOI0_INPLACE(ang);
    sineTable = eff_sin_t;
    ang &= 0xFFF;
    {
        float *sample = &sineTable[ang];
        radius = sub->params[1].xyz[0];
        scale = 0.0625f;
        wave = *sample;
    }
    center = origin;
    originX = center->pos[0];
    quarterTurn = ang + 0x400;
    component = wave * radius;
    ang = quarterTurn & 0xFFF;
    {
        u32 off = ang << 2;
        float *sample;
        height = sub->params[1].xyz[1];
        sample = (float *)((u8 *)sineTable + off);
        origin = (ScriptSub *)pc;
        sub->pos[0] = component * scale + originX;
        wave = *sample;
        if (relativeHeight) {
            sub->pos[2] = wave * radius * scale + center->pos[2];
            sub->pos[1] = center->pos[1] + height * scale;
        } else {
            height *= scale;
            component = center->pos[2];
            radius = wave * radius;
            sub->pos[1] = height;
            sub->pos[2] = radius * scale + component;
        }
        return (u16 *)origin;
    }
}

u16 *opf_cir(ScriptThread *th, u16 *pc)
{
    return opfOrbit(th, pc, 1);
}

u16 *opf_cir_y(ScriptThread *th, u16 *pc)
{
    return opfOrbit(th, pc, 0);
}

u16 *opf_cir2(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *s1;
    ScriptSub *s2;
    u32 ang;
    float *sin_tbl;
    float *p3;
    u32 off;
    float f0;
    float f1;
    float f2;
    float f3;
    float sc;
    float r;
    u32 bits;
    float d;

    s1 = opus_no_get(&th->pool, sub, sub->motion.id[0]);
    s2 = opus_no_get(&th->pool, sub, sub->motion.id[1]);
    ang = opfAngleBits(sub);
    VU0_FTOI0(ang, ang);
    sin_tbl = eff_sin_t;
    ang &= 0xFFF;
    off = ang << 2;
    r = sub->params[1].xyz[0];
    p3 = (float *)((u8 *)sin_tbl + off);
    sc = 0.0625f;
    f0 = *p3;
    ang += 0x400;
    f1 = s1->pos[0];
    ang &= 0xFFF;
    f0 *= r;
    off = ang << 2;
    p3 = (float *)((u8 *)sin_tbl + off);
    f2 = sub->params[1].xyz[1];
    f0 *= sc;
    f2 *= sc;
    f0 += f1;
    sub->pos[0] = f0;
    f0 = *p3;
    f1 = s1->pos[2];
    f0 *= r;
    f0 *= sc;
    f0 += f1;
    sub->pos[2] = f0;
    f1 = s1->pos[1];
    f1 += f2;
    sub->pos[1] = f1;
    f2 = s2->pos[2];
    f3 = s1->pos[2];
    f0 = s2->pos[0];
    f1 = s1->pos[0];
    f2 -= f3;
    f0 -= f1;
    f2 *= f2;
    f0 *= f0;
    f0 += f2;
    VU0_SQRT(bits, f0);
    MIPS_MTC1(d, bits);
    f1 = sub->params[0].xyz[0];
    r *= sc;
    f1 *= sc;
    f0 = d + f1;
    if (r < f0) {
        sub->flags.events &= 0xDFFF;
    } else {
        sub->flags.events |= 0x2000;
    }
    return pc;
}


static inline u16 *opfCircle(ScriptThread *th, u16 *pc, int xy)
{
    ScriptSub *s = EE_GET(ScriptSub *, th->sub);
    float angle = *OPUS_FLOAT_AT(s, s->motion.circle.angleOffset);
    float radius = *OPUS_FLOAT_AT(s, s->motion.circle.radiusOffset);
    float height = (s->motion.circle.heightOffset != 0) ? *OPUS_FLOAT_AT(s, s->motion.circle.heightOffset) : 0.0f;
    int ang = (int)angle & 0xFFF;
    int sineAxis = xy ? 1 : 0;
    int cosineAxis = xy ? 0 : 2;
    int heightAxis = xy ? 2 : 1;
    float sineBase = s->params[1].xyz[sineAxis];
    float scale = 0.0625f;
    float cosineBase = s->params[1].xyz[cosineAxis];
    float heightBase = s->params[1].xyz[heightAxis];
    float t;

    t = eff_sin_t[ang];
    s->pos[sineAxis] = (t * radius + sineBase) * scale;
    t = eff_sin_t[(ang + 0x400) & 0xFFF];
    s->pos[cosineAxis] = (t * radius + cosineBase) * scale;
    s->pos[heightAxis] = (heightBase + height) * scale;
    return pc;
}

u16 *opf_cir_gw(ScriptThread *th, u16 *pc)
{
    return opfCircle(th, pc, 0);
}

u16 *opf_cirz_gw(ScriptThread *th, u16 *pc)
{
    return opfCircle(th, pc, 1);
}

u16 *opf_sph(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    float *point = th->m40[0];
    ScriptSub *origin = opus_no_get(&th->pool, sub, sub->motion.id[0]);
    u_long128 q;
    u32 z;

    op_unit_m(th);
    op_rt_m(th, th, sub->params[0].xyz, origin->pos);
    op_xyz_scale(point, sub->params[1].xyz, 0.0625f);
    op_apply_m_w1(point, th, point);
    q = *(u_long128 *)point;
    OPF_STORE_XY(sub, offsetof(ScriptSub, pos), q);
    OPF_GET_Z_APART(z, q);
    __builtin_memcpy(&sub->pos[2], &z, sizeof(z));
    return pc;
}

/* Store xyz only. The fourth lane belongs to the script. */
static inline void opfStorePosition(float *dst, u_long128 q)
{
    u32 z;
    OPF_STORE_XY(dst, 0, q);
    OPF_GET_Z(z, q);
    __builtin_memcpy(&dst[2], &z, sizeof(z));
}

u16 *opf_rel(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    OpusPool *pool = &th->pool;
    ScriptSub *first;
    ScriptSub *second;
    float *factor;
    float *dst;
    float *start;
    float *end;
    u_long128 q;

    {
        s16 idx1 = sub->motion.id[0];
        ScriptSub *owner = sub;
        first = opus_no_get(pool, owner, idx1);
    }
    {
        int idx2 = sub->motion.id[1];
        ScriptSub *owner;
        owner = sub;
        second = opus_no_get(pool, owner, idx2);
    }
    dst = sub->pos;
    start = first->pos;
    end = second->pos;
    factor = sub->params[1].xyz;
    q = opf_lerp(factor, start, end);
    opfStorePosition(dst, q);
    return pc;
}

u16 *opf_rel2(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *target = opus_no_get(&th->pool, sub, sub->motion.id[0]);
    float x = sub->interpolationStartX;
    float *dst;
    float *end;
    float *factor;
    u_long128 q;

    dst = sub->pos;
    end = target->pos;
    factor = sub->params[1].xyz;
    th->result.vectors[0].x = x;
    th->result.vectors[0].y = sub->params[1].xyz[1];
    th->result.vectors[0].z = sub->params[1].xyz[2];
    q = opf_lerp(factor, th->result.values[0], end);
    opfStorePosition(dst, q);
    return pc;
}

extern char g_OpfSplNoTableMsg[];
void DebugPrintf(char *fmt, ...);
void func_002EA328(int status) __attribute__((noreturn));

void opf_spl_gw(ScriptThread *th, u16 *pc)
{
    ScriptSub *sub = EE_GET(ScriptSub *, th->sub);
    ScriptSub *base = opus_no_get(&th->pool, sub, sub->motion.spline.source);
    OpuSplBuf *sp = EE_GET(struct OpuSplBuf *, base->work.spline);

    if (sp == 0) {
        DebugPrintf(g_OpfSplNoTableMsg);
        func_002EA328(1);
    }
    op_spline_xyz(th->result.values[0], *OPUS_FLOAT_AT(sub, sub->motion.spline.factorOffset) * (1.0f / 256.0f), EE_GET(float *, sp->path.values), EE_GET(float *, sp->table), sp->count);
    if (sp->local != 0) {
        op_xyz_scale(sub->pos, th->result.values[0], 16.0f);
    } else {
        op_xyz_scale(sub->pos, th->result.values[0], 1.0f);
    }
}
