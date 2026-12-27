/* tu_021 0x113ff8-0x115e70: low; ~Ch (config/tu_map.tsv) */
/* Cloth simulation of characters. Ch_DrawMain runs it for each drawn character: it moves the loose vertices of the
 * cloth by gravity, wind and the motion of the body, keeps their distances with rods (longest, shortest or fixed
 * length), and pushes them out of the body's collision shapes. Extra passes settle the cloth when the character jumps
 * to another place; their number depends on the character. It also holds the global and per-character wind. */
#include "common.h"
#include "ffx_features.h"
#include "vu0.h"
#include "ffx/vu0_lib.h"
#include "ffx/chr_cmd.h"
#include "ffx/atel_chr_cmd.h"
#include "ffx/atel_actor_table.h"
#include "ffx/chr_gs_packet.h"
#include "ffx/chr_motion_names.h"

typedef struct ClothSpring {
    s16 h0;
    s16 h2;
    float f4;
    float f8;
} ClothSpring;

typedef struct ClothVec4 {
    float x;
    float y;
    float z;
    float w;
} ClothVec4;

float sqrtf(float x);

static __inline__ float clothSafeDiv(float num, float d)
{
    if (ffxFeatures.fixFpuClamp && (!(d > 1e-6f))) {
        return 0.0f;
    }
    return num / d;
}

static __inline__ float clothSafeSqrt(float d2)
{
    if (ffxFeatures.fixFpuClamp && (!(d2 > 0.0f))) {
        return 0.0f;
    }
    return sqrtf(d2);
}

void Sg_ClothRodMaxPin(ClothSpring *c, int n, ClothVec4 *verts)
{
    ClothVec4 *sp = (ClothVec4 *)EE_ADDR(0x70000000);

    for (; n--; c++) {
        ClothVec4 *v0 = &verts[c->h0];
        ClothVec4 *v1 = &verts[c->h2];
        float d2;

        vu0_sub_xyz_vf4(sp, v1, v0);
        d2 = vu0_dot_xyz_vf4(sp, sp);
        if (d2 > c->f8) {
            float d = clothSafeSqrt(d2);
            vu0_scale_xyz_vf4(sp, sp, clothSafeDiv(c->f4, d));
            vu0_add_xyz_vf4(v1, v0, sp);
        }
    }
}

void Sg_ClothRodMax(ClothSpring *c, int n, ClothVec4 *verts)
{
    ClothVec4 *sp = (ClothVec4 *)EE_ADDR(0x70000000);

    for (; n--; c++) {
        ClothVec4 *v0 = &verts[c->h0];
        ClothVec4 *v1 = &verts[c->h2];
        float d2;

        vu0_sub_xyz_vf4(sp, v1, v0);
        d2 = vu0_dot_xyz_vf4(sp, sp);
        if (d2 > c->f8) {
            float d = clothSafeSqrt(d2);
            vu0_scale_xyz_vf4(sp, sp, clothSafeDiv(d - c->f4, d) * 0.5f);
            vu0_add_xyz_vf4(v0, v0, sp);
            vu0_sub_xyz_vf4(v1, v1, sp);
        }
    }
}

void Sg_ClothRodMinPin(ClothSpring *c, int n, ClothVec4 *verts)
{
    ClothVec4 *sp = (ClothVec4 *)EE_ADDR(0x70000000);

    for (; n--; c++) {
        ClothVec4 *v0 = &verts[c->h0];
        ClothVec4 *v1 = &verts[c->h2];
        float d2;

        vu0_sub_xyz_vf4(sp, v1, v0);
        d2 = vu0_dot_xyz_vf4(sp, sp);
        if (d2 < c->f8) {
            float d = clothSafeSqrt(d2);
            vu0_scale_xyz_vf4(sp, sp, clothSafeDiv(c->f4, d));
            vu0_add_xyz_vf4(v1, v0, sp);
        }
    }
}

void Sg_ClothRodMin(ClothSpring *c, int n, ClothVec4 *verts)
{
    ClothVec4 *sp = (ClothVec4 *)EE_ADDR(0x70000000);

    for (; n--; c++) {
        ClothVec4 *v0 = &verts[c->h0];
        ClothVec4 *v1 = &verts[c->h2];
        float d2;

        vu0_sub_xyz_vf4(sp, v1, v0);
        d2 = vu0_dot_xyz_vf4(sp, sp);
        if (d2 < c->f8) {
            float d = clothSafeSqrt(d2);
            vu0_scale_xyz_vf4(sp, sp, clothSafeDiv(d - c->f4, d) * 0.5f);
            vu0_add_xyz_vf4(v0, v0, sp);
            vu0_sub_xyz_vf4(v1, v1, sp);
        }
    }
}

void Sg_ClothRodFixPin(ClothSpring *c, int n, ClothVec4 *verts)
{
    ClothVec4 *sp = (ClothVec4 *)EE_ADDR(0x70000000);

    for (; n--; c++) {
        ClothVec4 *v0 = &verts[c->h0];
        ClothVec4 *v1 = &verts[c->h2];
        float d2;
        float d;

        vu0_sub_xyz_vf4(sp, v1, v0);
        d2 = vu0_dot_xyz_vf4(sp, sp);
        d = clothSafeSqrt(d2);
        vu0_scale_xyz_vf4(sp, sp, clothSafeDiv(c->f4, d));
        vu0_add_xyz_vf4(v1, v0, sp);
    }
}

void Sg_ClothRodFix(ClothSpring *c, int n, ClothVec4 *verts)
{
    ClothVec4 *sp = (ClothVec4 *)EE_ADDR(0x70000000);

    for (; n--; c++) {
        ClothVec4 *v0 = &verts[c->h0];
        ClothVec4 *v1 = &verts[c->h2];
        float d2;
        float d;

        vu0_sub_xyz_vf4(sp, v1, v0);
        d2 = vu0_dot_xyz_vf4(sp, sp);
        d = clothSafeSqrt(d2);
        vu0_scale_xyz_vf4(sp, sp, clothSafeDiv(d - c->f4, d) * 0.5f);
        vu0_add_xyz_vf4(v0, v0, sp);
        vu0_sub_xyz_vf4(v1, v1, sp);
    }
}

typedef struct ClothVert {
    float x;
    float y;
    float z;
    float w;
} __attribute__((aligned(8))) ClothVert;

typedef struct ClothMeshGroup {
    s8 pad0[8];
    DISC_WORD(u16) indices;
    s8 padC[7];
    s8 fixed_count;
    s8 pad14[8];
    s16 vert_count;
    s8 pad1E[6];
} ClothMeshGroup;

typedef struct ClothMeshInfo {
    s8 pad0[0x18];
    u16 group_count;
    s8 pad1A[2];
    DISC_WORD(ClothMeshGroup) groups;
} ClothMeshInfo;

void Ch_ClothResetRelation(Chr *);

void Ch_ClothReset2(void *a)
{
    Chr *chr = a;
    ClothVert unused; /* DEBT(PADDING): unused 16-byte vector in the original frame */
    s32 i;

    if (!((s32)(((s64)chr->flags.raw << 11) >> 32) & 1)) {
        return;
    }

    for (i = 0; i < chr->hdr->modelCount; i++) {
        ChrEnt *slot = &chr->ents[i];
        ClothMeshInfo *info = (ClothMeshInfo *)slot->data;
        ClothVert *dst;
        s32 j;

        if (info->group_count == 0) {
            continue;
        }
        dst = slot->work0C;
        if (dst == 0) {
            return;
        }
        for (j = 0; j < info->group_count; j++) {
            ClothMeshGroup *sub = &DISC_PTR(ClothMeshGroup, info->groups)[j];
            u16 *idx = DISC_PTR(u16, sub->indices);
            s32 total = sub->vert_count + sub->fixed_count;
            s32 k;

            for (k = 0; k < sub->vert_count; k++) {
                ClothVert *v = &dst[k + total];
                dst[k] = ((ClothVert *)slot->positions)[*idx++];
                v->x = v->y = v->z = 0.0f;
                *(ClothVert *)((u8 *)v + (total << 4)) = dst[k];
            }
            dst += total * 3;
        }
    }

    chr->flags.raw |= 0x800000;
    Ch_ClothResetRelation(chr);
}

void Ch_ClothReset(void *a)
{
    Ch_ReserveCalcNorm2(a);
    Ch_ClothReset2(a);
}

void func_001148E0(float v)
{
    D_0057F640 = v;
}

void Sg_GlobalSetWind(float x, float y, float z)
{
    g_SgWindDirH = y;
    g_SgWindDirV = z;
    g_SgWindSpeed = x;
}

void Sg_GlobalGetWind(float *x, float *y, float *z)
{
    if (y != 0) {
        *y = g_SgWindDirH;
    }
    if (z != 0) {
        *z = g_SgWindDirV;
    }
    if (x != 0) {
        *x = g_SgWindSpeed;
    }
}

void Sg_GlobalInitWind(void) {
    g_SgWindDirH = 0.0f;
    g_SgWindDirV = 0.0f;
    g_SgWindSpeed = 0.01f;
}

void Ch_WindSetEnable(Chr *chr, s32 v)
{
    FLAGS_SET(chr, 33, v);
}

s32 Ch_WindGetEnable(Chr *chr)
{
    return (s32)((u64)chr->flags.raw >> 33) & 1;
}

void Ch_WindSet(Chr *chr, float x, float y, float z)
{
    chr->windDirH = y;
    chr->windDirV = z;
    chr->windSpeed = x;
    Ch_WindSetEnable(chr, 1);
}

void Ch_WindGet(Chr *chr, float *x, float *y, float *z)
{
    if (y != 0) {
        *y = chr->windDirH;
    }
    if (z != 0) {
        *z = chr->windDirV;
    }
    if (x != 0) {
        *x = chr->windSpeed;
    }
}

void Sg_MatrixApplyVec3(Vec4 *dst, const Vec4 *basis, const Vec4 *direction)
{
    vu0_apply_basis_vf4(dst, basis, direction);
}

void Ch_ClothSetFast(Chr *c) {
 c->clothFast = 1;
 c->u828.s.f828 = 0;
 switch(c->id) {
 case 7: case 107: c->clothFastRepeat=20; break;
 case 2: case 3: case 45: case 102: case 103: c->clothFastRepeat=10; c->u828.s.f828=2.0f; break;
 case 6: case 106: c->clothFastRepeat=15; break;
 case 1: case 4: case 44: case 101: case 104: case 122: c->clothFastRepeat=10; break;
 default:c->clothFastRepeat=1;break;
 }
}

int Ch_ClothSetAtariJimenCheck(Chr *chr)
{
    chr->u828.flags2 &= ~(1ULL << 35);
    if (chr->id == 2 || chr->id == 0x66) {
        switch (chr->vm.sequence) {
        case 0x2113D:
        case 0x2113E:
        case 0x2113F:
        case 0x6610CC:
            chr->u828.flags2 |= (1ULL << 35);
            break;
        }
    }
    NO_RESULT;
}

void Ch_ClothSetParaEdit(s8 v)
{
    g_ChrClothParaEdit = v;
}

s8 Ch_ClothGetParaEdit(void)
{
    return g_ChrClothParaEdit;
}

void Ch_ClothSetY(float v)
{
    g_ChrClothY = v;
}

void Ch_ClothSetXZ(float v)
{
    g_ChrClothXZ = v;
}

void Ch_ClothEnableGrav(Chr *chr, int v)
{
    u64 *w = &chr->u828.flags2;

    *w = (*w & ~(1ULL << 32)) | ((u64)(v & 1) << 32);
}


typedef struct ClothPin { float position[4]; s16 h10; u8 pad12[0xE]; } ClothPin;

typedef struct ClothGrp {
    s16 h0;
    s16 h2;
    float f4;
    DISC_WORD(u16) idx;
    DISC_WORD(s16) springs;
    u8 pad10[2];
    s8 b12;
    s8 b13;
    DISC_WORD(s16) p14;
    float f18;
    s16 h1C;
    s16 h1E;
    DISC_WORD(ClothPin) p20;
} ClothGrp;

typedef struct ClothInfoB {
    u16 h0;
    u8 pad2[0x16];
    u16 group_count;
    u8 pad1A[2];
    DISC_WORD(ClothGrp) groups;
} ClothInfoB;

typedef struct ClothCol {
    float f0;
    float f4;
    s16 h8;
    s16 hA;
    float fC;
    u8 pad10[0x30];
} ClothCol;

typedef struct ClothHdrB {
    u8 pad0[6];
    u16 cloth_count;
    u8 pad8[0x24];
    u16 h2C;
    u8 pad2E[2];
    DISC_WORD(ClothCol) cols;
} ClothHdrB;

void Sg_CreateVectorFromHV(void *out, float a, float b);
void sceVu0TransposeMatrix(void *a, void *b);

#define SPR ((ClothVec4 *)EE_ADDR(0x70000000))
#define BONE(n) ((u8 *)chr->slots[n].baseMatrix)

/* DEBT(TYPE): non-void (no value is produced): v0 stays live at the exit, which keeps the first flag test out of the delay slot */
int Sg_ClothStep(Chr *chr)
{
    float m0[16];
    float m1[16];
    float m2[16];
    float m3[16];
    ClothVert v100;
    ClothVert pad110;
    ClothVert v120;
    ClothVert pad130[2];
    ClothVec4 v150;
    ClothVec4 v160;
    ClothVec4 v170;
    ClothVec4 v180;
    float pad190[16];
    float scale, wind, f27, f25, f23, dist, f28, f24, f20, damp, len;
    ChrEnt *work;
    ClothInfoB *info;
    int repeat;
    int soft;
    int reset;
    int total;
    int has_plane;
    ClothVert *wp;
    int i, j, k, c;
    ClothCol *col;
    ClothVec4 *cw;
    ClothVert *v;
    ClothVec4 *spr = (ClothVec4 *)EE_ADDR(0x70000000);

    if (!((s32)(((s64)chr->flags.raw << 11) >> 32) & 1)) {
        NO_RESULT;
    }
    if (!((s32)(((s64)chr->flags.raw << 10) >> 32) & 1)) {
        NO_RESULT;
    }
    scale = chr->param->invDataScale;
    if ((u32)(chr->u828.flags2 >> 35) & 1) {
        chr->u828.flags2 &= ~(1ULL << 34);
    }
    has_plane = (u32)(chr->u828.flags2 >> 35) & 1;
    if ((u32)((u64)chr->flags.raw >> 33) & 1) {
        wind = chr->windSpeed * scale;
        Sg_CreateVectorFromHV(&v120, chr->windDirH, chr->windDirV);
    } else {
        wind = g_SgWindSpeed * scale;
        Sg_CreateVectorFromHV(&v120, g_SgWindDirH, g_SgWindDirV);
    }
    f27 = chr->f820;
    wp = &v100;
    f25 = chr->f824;
    vu0_sub_xyz_vf4(wp, &chr->previousBottom, &chr->bottom);
    f23 = chr->position.y - chr->previousPosition.y;
    dist = sqrtf(vu0_dot_xyz_vf4(wp, wp));
    f28 = 0.0f;
    if (MsBattleCheck() != 0) {
        chr->u828.flags2 &= ~(1ULL << 34);
        dist = 0.0f;
        f24 = 17.0f;
        f23 = 0.0f;
        if (chr->id == 3 && (u32)(chr->vm.sequence - 0x310B0) < 2) {
            f25 = 0.0f;
            f27 = 0.0f;
        }
        if (chr->u828.s.f828 != 0.0f) {
            f28 = chr->u828.s.f828;
        }
    } else {
        int far = (0.1f < dist) ? 1 : 0;
        if (far) {
            f24 = 3.4f;
            if ((u32)(chr->u828.flags2 >> 33) & 1) {
                f24 = 1.7f;
            }
        } else {
            f24 = 0.3f;
            if ((u32)(chr->u828.flags2 >> 33) & 1) {
                f24 = 0.15f;
            }
        }
    }
    f20 = scale * scale;
    chr->u828.flags2 &= ~(1ULL << 33);
    repeat = 0;
    f23 *= f20;
    reset = 0;
    if (chr->clothFast != 0 || f24 < dist || ((u32)(chr->u828.flags2 >> 34) & 1)) {
        reset = 1;
        repeat = chr->clothFastRepeat;
    }
    chr->u828.flags2 &= ~(1ULL << 34);
    if (has_plane) {
        chr->position.w = 1.0f;
        v170.x = 0.0f;
        v170.y = 0.0f;
        v170.z = 0.0f;
        v170.w = 1.0f;
        sceVu0TransposeMatrix(m3, chr->rootBone.matrix50);
        {
            ClothVec4 *p170;

            Sg_MatrixApplyVec3((p170 = &v170, (Vec4 *)&v180), (Vec4 *)m3, (Vec4 *)chr->normal);
            sceVu0ApplyMatrix(&v160, chr->rootBone.matrix10, p170);
        }
    }
    do {
        for (i = 0; i < ((ClothHdrB *)chr->hdr)->cloth_count; i++) {
            ClothVert *verts;

            work = &chr->ents[i];
            info = (ClothInfoB *)work->data;
            if (info->group_count == 0) {
                continue;
            }
            sceVu0MulMatrix(m1, chr->rootBone.matrix10, BONE(info->h0));
            soft = chr->clothFast == 0;
            if ((s32)(((s64)chr->flags.raw << 9) >> 32) & 1) {
                v150.x = v150.y = v150.z = 0.0f;
            } else {
                v150.x = work->clothOrigin[0] - m1[12];
                v150.y = work->clothOrigin[1] - m1[13];
                v150.z = work->clothOrigin[2] - m1[14];
                len = vu0_dot_xyz_vf4(&v150, &v150);
                len = sqrtf(len);
                if (f24 < len) {
                    soft = 0;
                    reset = 1;
                    repeat = chr->clothFastRepeat;
                    v150.x = v150.y = v150.z = 0.0f;
                } else {
                    len = len / 1.7f;
                    v150.x *= f20;
                    v150.y *= f20;
                    v150.z *= f20;
                    len = len * len;
                    if (f28 != 0.0f) {
                        if (chr->u828.s.f828 < len) {
                            len = chr->u828.s.f828;
                        }
                    }
                    if ((s32)(chr->u828.flags2 >> 32) & 1) {
                        v150.y = (v150.y + f23) * f27;
                    } else {
                        v150.y = 0.0f;
                    }
                    {
                        float t = f25 * len;

                        v150.x *= t;
                        v150.z *= t;
                    }
                }
            }
            work->clothOrigin[0] = m1[12];
            work->clothOrigin[1] = m1[13];
            work->clothOrigin[2] = m1[14];
            sceVu0InversMatrix(m0, m1);
            for (c = 0; c < ((ClothHdrB *)chr->hdr)->h2C; c++) {
                col = &DISC_PTR(ClothCol, ((ClothHdrB *)chr->hdr)->cols)[c];
                cw = (ClothVec4 *)((u8 *)chr->collisionWork + c * 0x60);

                sceVu0MulMatrix(m2, chr->rootBone.matrix10, BONE(col->hA));
                if ((u32)((u16)col->h8 - 1) < 2) {
                    Sg_MatrixApplyVec3((Vec4 *)(cw + 1), (Vec4 *)BONE(col->hA), (Vec4 *)((u8 *)col + 0x20));
                }
                sceVu0ApplyMatrix(SPR, m2, (u8 *)col + 0x10);
                sceVu0ApplyMatrix(cw, m0, SPR);
                cw->x *= f20;
                cw->y *= f20;
                cw->z *= f20;
            }
            if (has_plane) {
                sceVu0ApplyMatrix(&v170, m0, &v160);
                v170.x *= f20;
                v170.y *= f20;
                v170.z *= f20;
            }
            sceVu0InversMatrix(m3, BONE(info->h0));
            verts = work->work0C;
            for (j = 0; j < info->group_count; j++) {
                ClothGrp *grp = &DISC_PTR(ClothGrp, info->groups)[j];
                u16 *idx;
                s16 *sp;
                int type;

                damp = 0.0f;
                if (soft) {
                    damp = grp->f18;
                }
                {
                    int r = rand() % 1000;

                    v100 = v120;
                    len = (float)r * wind;
                    v100.x = v100.x * len + v150.x;
                    v100.y = v100.y * len + v150.y;
                    v100.z = v100.z * len + v150.z;
                }
                if (reset) {
                    v100.y = scale * 100.0f * 1000.0f;
                } else {
                    v100.y = v100.y + grp->f4 * scale;
                }
                v100.y = v100.y + grp->f4 * scale;
                k = 0;
                Sg_MatrixApplyVec3((Vec4 *)wp, (Vec4 *)m0, (Vec4 *)wp);
                for (; k < grp->b13; k++) {
                    sceVu0MulMatrix(m2, m3, BONE(DISC_PTR(ClothPin, grp->p20)[k].h10));
                    sceVu0ApplyMatrix(&verts[grp->h1C + k], m2, &DISC_PTR(ClothPin, grp->p20)[k]);
                }
                total = grp->h1C + grp->b13;
                idx = DISC_PTR(u16, grp->idx);
                for (k = 0; k < grp->h0; k++) {
                    verts[k] = ((ClothVert *)work->positions)[*idx++];
                }
                if (soft) {
                    for (k = grp->h0; k < grp->h1C; k++) {
                        verts[k].x += v100.x + verts[k + total].x;
                        verts[k].y += v100.y + verts[k + total].y;
                        verts[k].z += v100.z + verts[k + total].z;
                    }
                } else {
                    for (k = grp->h0; k < grp->h1C; k++) {
                        verts[k].x += v100.x;
                        verts[k].y += v100.y;
                        verts[k].z += v100.z;
                    }
                }
                sp = DISC_PTR(s16, grp->springs);
                while ((type = *sp) != 0) {
                    int n = sp[1];

                    sp += 6;

                    switch (type) {
                    case 1:
                        Sg_ClothRodMaxPin((ClothSpring *)sp, n, (ClothVec4 *)verts);
                        break;
                    case 2:
                        Sg_ClothRodMax((ClothSpring *)sp, n, (ClothVec4 *)verts);
                        break;
                    case 3:
                        Sg_ClothRodMinPin((ClothSpring *)sp, n, (ClothVec4 *)verts);
                        break;
                    case 4:
                        Sg_ClothRodMin((ClothSpring *)sp, n, (ClothVec4 *)verts);
                        break;
                    case 5:
                        Sg_ClothRodFixPin((ClothSpring *)sp, n, (ClothVec4 *)verts);
                        break;
                    case 6:
                        Sg_ClothRodFix((ClothSpring *)sp, n, (ClothVec4 *)verts);
                        break;
                    }
                    sp = (s16 *)((ClothSpring *)sp + n);
                }
                for (k = grp->h0; k < grp->h1C - grp->h1E; k++) {
                    ClothVert *vel, *prev;

                    v = &verts[k];

                    for (c = 0; c < grp->b12; c++) {
                        int ci = DISC_PTR(s16, grp->p14)[c];

                        col = &DISC_PTR(ClothCol, ((ClothHdrB *)chr->hdr)->cols)[ci];
                        cw = (ClothVec4 *)((u8 *)chr->collisionWork + ci * 0x60);

                        if (col->h8 == 0) {
                            vu0_sub_xyz_vf4(spr, v, cw);
                            len = vu0_dot_xyz_vf4(spr, spr);
                            if (len < col->f4) {
                                len = clothSafeSqrt(len);
                                if (!ffxFeatures.fixFpuClamp || len > 1e-6f) {
                                    spr->x /= len;
                                    spr->y /= len;
                                    spr->z /= len;
                                    spr->x *= col->f0 - len;
                                    spr->y *= col->f0 - len;
                                    spr->z *= col->f0 - len;
                                    v->x += spr->x;
                                    v->y += spr->y;
                                    v->z += spr->z;
                                }
                            }
                        } else if (col->h8 == 2) {
                            ClothVec4 v1D0;
                            float d;
                            float e;

                            vu0_sub_xyz_vf4(&v1D0, v, cw);
                            d = vu0_dot_xyz_vf4(&v1D0, cw + 1);
                            vu0_scale_xyz_vf4(spr, cw + 1, d);
                            vu0_sub_xyz_vf4(spr, &v1D0, spr);
                            e = vu0_dot_xyz_vf4(spr, spr);
                            d = d * col->fC;
                            len = e + d * d;
                            if (len < col->f4) {
                                len = clothSafeDiv(col->f0, clothSafeSqrt(len));
                                vu0_scale_xyz_vf4(spr, &v1D0, len);
                                vu0_add_xyz_vf4(v, cw, spr);
                            }
                        } else if (col->h8 == 1) {
                            vu0_sub_xyz_vf4(spr, v, cw);
                            len = vu0_dot_xyz_vf4(spr, cw + 1);
                            if (len < 0.0f) {
                                len = len * 1.2f;
                                vu0_scale_xyz_vf4(spr, cw + 1, len);
                                vu0_sub_xyz_vf4(v, v, spr);
                            }
                        }
                    }
                    if (has_plane) {
                        spr->x = v->x - v170.x;
                        spr->y = v->y - v170.y;
                        spr->z = v->z - v170.z;
                        len = spr->x * v180.x + spr->y * v180.y + spr->z * v180.z;
                        if (len < 0.0f) {
                            len *= 1.2f;
                            v->x -= len * v180.x;
                            v->y -= len * v180.y;
                            v->z -= len * v180.z;
                        }
                    }
                    vel = v + total;
                    prev = vel + total;
                    v->w = 1.0f;
                    ((ClothVert *)work->positions)[*idx] = *v;
                    vel->x = (v->x - prev->x) * damp;
                    vel->y = (v->y - prev->y) * damp;
                    vel->z = (v->z - prev->z) * damp;
                    *prev = *v;
                    idx++;
                }
                for (; k < grp->h1C; k++) {
                    ClothVert *vel, *prev;

                    v = &verts[k];

                    if (has_plane) {
                        spr->x = v->x - v170.x;
                        spr->y = v->y - v170.y;
                        spr->z = v->z - v170.z;
                        len = spr->x * v180.x + spr->y * v180.y + spr->z * v180.z;
                        if (len < 0.0f) {
                            len *= 1.2f;
                            v->x -= len * v180.x;
                            v->y -= len * v180.y;
                            v->z -= len * v180.z;
                        }
                    }
                    vel = v + total;
                    prev = vel + total;
                    v->w = 1.0f;
                    ((ClothVert *)work->positions)[*idx] = *v;
                    vel->x = (v->x - prev->x) * damp;
                    vel->y = (v->y - prev->y) * damp;
                    vel->z = (v->z - prev->z) * damp;
                    *prev = *v;
                    idx++;
                }
                verts += total * 3;
            }
        }
        reset = 0;
    } while (repeat-- != 0);
    chr->clothFast = 0;
    chr->flags.raw &= ~0x800000;
    NO_RESULT;
}

void Sg_VecAdd(Vec4 *dst, const Vec4 *a, const Vec4 *b)
{
    vu0_add_xyz_vf4(dst, a, b);
}

void Sg_VecSub(Vec4 *dst, const Vec4 *a, const Vec4 *b)
{
    vu0_sub_xyz_vf4(dst, a, b);
}

float Sg_VecDot(const Vec4 *a, const Vec4 *b)
{
    return vu0_dot_xyz_vf4(a, b);
}

void Sg_VecScale(Vec4 *dst, const Vec4 *src, float scale)
{
    VU0_SCALE_XYZ(dst, src, scale);
}

void Sg_VecCopy4(u_long128 *dst, u_long128 *src)
{
    libvu0_copy_vector(dst, src);
}
