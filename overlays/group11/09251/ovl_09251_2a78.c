/* PAL 0x01B02A78, matched. Recovered Antigravity effect dispatcher. */
#include "../transform_copy.h"

#include "ovl_resident.h"
typedef struct GravityEffect {
    EgoTask task;
    u32 state; /* 0x18 */
    u8 pad1C[0x10];
    s32 timer; /* 0x2C */
} GravityEffect;

typedef struct GravityTask {
    EgoTask *task;
    GravityEffect *effect;
} GravityTask;

typedef struct Msg3E58 {
    struct Sub0AD0 *pool;
    EgoNode *parent;
    void *source;
    s32 w0C;
    u8 b10;
    u8 pad11[3];
} Msg3E58;

typedef struct Msg5408 {
    void *node;
    EgoNode *parent;
    s32 actor;
    u8 flags;
    u8 pad0D[3];
} Msg5408;

typedef struct Sub0AD0 {
    u8 pad00[0x20];
    u8 sub20[0x54]; /* 0x20 */
    s32 w74;        /* 0x74 */
} Sub0AD0;

typedef struct Sub10E0 {
    u8 pad00[0x34];
    s32 w34; /* 0x34 */
    u8 pad38[0xC];
    u8 b44; /* 0x44 */
} Sub10E0;

typedef struct Sub09A0 {
    u8 pad00[0x30];
    float f30; /* 0x30 */
    float f34; /* 0x34 */
    float f38; /* 0x38 */
    u8 pad3C[0x24];
    float f60; /* 0x60 */
    float f64; /* 0x64 */
    float f68; /* 0x68 */
    float f6C; /* 0x6C */
} Sub09A0;

typedef struct Sub0A60 {
    u8 data[0x38];
} Sub0A60;

typedef struct Sub10A0 {
    u8 pad00[0x34];
    u8 b34; /* 0x34 */
} Sub10A0;

struct Chr;

typedef struct {
    EgoStdMat transform;
    struct Chr *character;
    s32 w154;
    u8 pad158[8];
} CharacterTransform;

extern void *D_01B00578;
extern void *D_01B0057C;
extern s32 D_01B00580;
extern s32 D_01B00580_b;
extern u8 D_01B00730[];
extern EgoNode D_01B00958;
extern EgoNode D_01B00978;
extern Sub09A0 D_01B009A0;
extern Sub0A60 D_01B00A60[2];
extern Sub0AD0 D_01B00AD0;
extern EgoIVec D_01B01010;
extern EgoIVec D_01B01070;
extern Sub10A0 D_01B010A0;
extern Sub10E0 D_01B010E0;
extern u8 D_01B01130[];
extern EgoVec D_01B011D0;
extern EgoVec D_01B01200[3];
extern EgoStdMat D_01B01320;
extern EgoStdMat D_01B015C0;
extern EgoStdMat D_01B015C0_b;
extern EgoStdMat D_01B01710;
extern u8 D_01B01860[];
extern CharacterTransform D_01B019B0[2];
extern CharacterTransform D_01B01B10;
extern CharacterTransform D_01B01B10_d;
extern u8 D_01B01C70[];
extern EgoNdPart D_01B01D70[4];
extern u8 D_01B02170[];
extern struct HeapMgr D_01B10630;
extern void *D_01B1065C;

extern struct Chr *MsGetChrHandle(int arg);
extern s32 MsEffectCheckMotion(s32 a0);
extern void MsEffectEndMotion(s32 a0, s32 a1);
extern void MsSetMove(int id, int mode, int target, float speed, int frames, int d0, int d1,
                      float offset, float scale, float z, float accel);

extern void EgoTgts_init(void *msg);
extern void func_01B05408(void *msg);
extern void func_01B081A8(void *msg);
extern void EgoBgVal_start_fade(void *msg);
extern void EgoBgVal_start_fade_with_threshold(void *msg);
extern void func_01B08E60(void *msg);
extern void func_01B09330(void *msg);
extern void func_01B09DA0(void *msg);
extern void EgoChrAng_init(void *msg);
extern void func_01B0B2C0(void *msg);
extern void func_01B0CB78(void *msg);
extern void func_01B0D9F0(void *msg);
extern void func_01B0DA28(void *msg);
extern void func_01B0E298(void *msg);
extern void EgoListItm_unlink(void *msg);

static __inline__ void call_f2f0(void *p)
{
    void *m = p;
    EgoListItm_unlink(&m);
}

/* DEBT(FAKE): Some overlay addresses in cases 20-22 are split into 0x01B00000/0x01B10000
 * bases plus offsets to prevent ee-gcc CSE/GCSE from hoisting repeated addresses into
 * callee-saved registers across calls. */
void electrocute_scene_task(GravityTask *a0)
{
    u8 *r_16_1;
    register union { void *p; s32 i; } r_2_1; /* DEBT(TYPE): unpinned int/ptr causes GCSE hoist (-8B) on pinned $v0 */
    u8 *hs1;
    u8 *hv1_1;
    register union { u8 *p; s32 i; } r_5_1; /* DEBT(TYPE): unpinned int/ptr causes GCSE hoist (-8B) on pinned $a1 */
    union {
        void *w[6];
        float f[6];
        Msg3E58 m3e58;
        Msg5408 m5408;
        TransformCopy copy;
        EgoPartArg part;
        struct {
            CharacterTransform *target;
            EgoNode *parent;
            EgoVec *position;
            EgoIVec *rotation;
            EgoVec *scale;
        } bind;
    } msg;       /* sp+0x00 */
    GravityEffect *fp = a0->effect;

retry:
    switch (fp->state) {
    case 0: {
        Sub0AD0 *s0 = &D_01B00AD0;
        EgoNode *s3 = &D_01B00958;
        Sub10E0 *s2 = &D_01B010E0;
        s32 s5 = 1;

        msg.m3e58.pool = s0;
        msg.m3e58.parent = s3;
        msg.m3e58.source = D_01B0057C;
        msg.m3e58.w0C = 0;
        msg.m3e58.b10 = s5;
        EgoTgts_init(&msg);

        msg.m5408.node = D_01B01130;
        msg.m5408.parent = s3;
        msg.m5408.actor = D_01B00580;
        msg.m5408.flags = 0;
        func_01B05408(&msg);

        msg.w[0] = s2;
        msg.w[1] = s3;
        msg.w[2] = s0->sub20;
        func_01B09330(&msg);

        msg.w[0] = &D_01B009A0;
        s2->b44 = 3;
        msg.w[1] = &D_01B00978;
        s2->w34 = 0;
        func_01B081A8(&msg);

        {
            Sub0A60 *a = D_01B00A60;
            u8 *s1 = D_01B00730;

            msg.w[0] = &a[0];
            msg.w[1] = s3;
            msg.w[2] = s1;
            msg.w[3] = s2;
            msg.w[4] = D_01B00578;
            msg.w[5] = 0;
            func_01B0DA28(&msg);

            msg.w[0] = &a[1];
            msg.w[1] = s3;
            msg.w[2] = s1;
            msg.w[3] = s2;
            msg.w[4] = D_01B00578;
            ((struct { void *p[5]; s32 mode; } *)&msg)->mode = s5;
            func_01B0DA28(&msg);

            msg.w[0] = &a[1];
            msg.w[1] = 0;
            func_01B0D9F0(&msg);
        }

        fp->state = 10;
    } break;

    case 10: {
        Sub0AD0 *s0 = &D_01B00AD0;
        s32 r = MsEffectSetMotion(D_01B00580, 0xB2);
        MsSetMove(D_01B00580, 2, s0->w74, 0.0f, r, 0, 0, 10.0f, 1.0f, 0.0f, 0.0f);
        fp->state++;
    } break;

    case 11:
        if (MsEffectCheckMotion(D_01B00580) != 0) {
            fp->state = 20;
            goto retry; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        break;

    case 20: {
        u8 *hs2 = (u8 *)EE_ADDR(0x01B00000);
        Sub0A60 *pv0 = &D_01B00A60[0];
        EgoVec *s0;
        EgoIVec *s3;
        CharacterTransform *s2;
        EgoVec *s4;
        EgoVec *s5;
        float f1_20;
        float fm2000;
        s0 = &D_01B01200[0];
        s3 = &D_01B01010;
        s2 = (CharacterTransform *)(hs2 + 0x19B0);
        s4 = &s0[1];

        msg.w[0] = pv0;
        msg.w[1] = 0;
        func_01B0D9F0(&msg);

        f1_20 = 1.0f;
        hs1 = (u8 *)&D_01B00958;
        msg.w[0] = s3;
        msg.w[1] = (EgoNode *)hs1;
        s5 = &s0[2];
        func_01B09DA0(&msg);

        fm2000 = -2000.0f;
        s3->v.x = 0;
        s3->v.y = -0x4000;
        s3->v.z = 0;

        msg.w[0] = s0;
        msg.w[1] = (EgoNode *)hs1;
        func_01B08E60(&msg);

        s0->v.x = f1_20;
        s0->v.y = 0.6f;
        s0->v.z = f1_20;
        s0->v.w = 0.1f;

        msg.w[0] = s4;
        msg.w[1] = (EgoNode *)hs1;
        func_01B08E60(&msg);

        {
            float f1200 = 1200.0f;
            void *a0p;
            a0p = &msg;
            msg.bind.position = s4;
            s4->v.z = f1200;
            s4->v.x = fm2000;
            s4->v.y = 0.0f;
            s4->v.w = f1_20;
            msg.bind.target = s2;
            msg.bind.parent = (EgoNode *)hs1;
            msg.bind.rotation = s3;
            msg.bind.scale = s0;
            func_01B0CB78(a0p);
        }

        {
            s32 arg = D_01B00580_b;
            s32 one = 1;
            s2->transform.order = one;
            s2->character = MsGetChrHandle(arg);
        }
        s2->w154 = 0x16;

        msg.w[0] = s5;
        msg.w[1] = (EgoNode *)hs1;
        func_01B08E60(&msg);

        {
            float fm1200 = -1200.0f;
            void *a0p;
            s5->v.x = fm2000;
            r_5_1.p = (u8 *)&D_01B01B10;
            s5->v.z = fm1200;
            a0p = &msg;
            s5->v.w = f1_20;
            msg.bind.parent = (EgoNode *)hs1;
            msg.bind.position = s5;
            msg.bind.rotation = s3;
            msg.bind.scale = s0;
            s5->v.y = 0.0f;
            msg.bind.target = (CharacterTransform *)r_5_1.p;
            func_01B0CB78(a0p);
        }

        {
            s32 arg1 = D_01B00580;
            CharacterTransform *p1;
            struct Chr *h;
            hv1_1 = (u8 *)EE_ADDR(0x01B00000);
            r_5_1.i = 1;
            p1 = (CharacterTransform *)(hv1_1 + 0x1B10);
            p1->transform.order = r_5_1.i;
            h = MsGetChrHandle(arg1);
            {
                u8 *hv1 = (u8 *)EE_ADDR(0x01B00000);
                CharacterTransform *p2;
                CharacterTransform *p3;
                s32 arg2;
                s32 cb3;
                r_5_1.p = (u8 *)EE_ADDR(0x01B00000);
                arg2 = *(s32 *)(hv1 + 0x0580);
                p2 = (CharacterTransform *)(r_5_1.p + 0x1B10);
                p2->w154 = 0x36;
                p3 = &D_01B01B10_d;
                cb3 = 0xB3;
                p3->character = h;
                MsEffectSetMotion(arg2, cb3);
            }
        }
        fp->state++;
        fp->timer = 0;
    } break;

    case 21:
        if (fp->timer >= 3) {
            EgoNdPart *s0;
            void *v0_0;
            EgoNode *s4;
            struct HeapMgr *s5;
            EgoNdPart *s6;
            EgoStdMat *s2;
            CharacterTransform *s7;
            EgoNode *s3;

            {
                void *a0p;
                r_5_1.p = (u8 *)EE_ADDR(0x01B10000);
                s0 = D_01B01D70;
                v0_0 = *(void **)(r_5_1.p + 0x065C);
                hs1 = (u8 *)&D_01B019B0[0];
                s4 = &D_01B00978;
                s5 = &D_01B10630;
                s6 = &s0[2];
                msg.part.obj = s0;
                s2 = &D_01B01710;
                s0 = &s0[3];
                msg.part.res = v0_0;
                msg.part.parent = s4;
                a0p = &msg;
                msg.part.transform = &((CharacterTransform *)hs1)->transform;
                s7 = &((CharacterTransform *)hs1)[1];
                msg.part.heap = s5;
                msg.part.idx = 0;
                func_01B0E298(a0p);
            }

            s3 = &D_01B00958;

            msg.copy.target = s2;
            msg.copy.parent = s3;
            msg.copy.source = &((CharacterTransform *)hs1)->transform;
            EgoFixMat_init(&msg.copy);

            {
                void *res = D_01B1065C;
                void *a0p = &msg;
                r_5_1.i = 3;
                msg.part.obj = s6;
                msg.part.transform = s2;
                msg.part.res = res;
                msg.part.parent = s4;
                msg.part.heap = s5;
                msg.part.idx = r_5_1.i;
                func_01B0E298(a0p);
            }

            {
                void *v0;
                EgoNdPart *a1;
                void *a0p;
                r_5_1.p = (u8 *)EE_ADDR(0x01B00000);
                v0 = D_01B1065C;
                a1 = (EgoNdPart *)(r_5_1.p + 0x1E70);
                a0p = &msg;
                msg.part.obj = a1;
                msg.part.res = v0;
                msg.part.parent = s4;
                msg.part.transform = &s7->transform;
                msg.part.heap = s5;
                msg.part.idx = 0;
                func_01B0E298(a0p);
            }

            {
                EgoStdMat *p1860 = (EgoStdMat *)D_01B01860;
                TransformCopy *a0p = &msg.copy;
                msg.copy.parent = s3;
                msg.copy.source = &s7->transform;
                msg.copy.target = p1860;
                EgoFixMat_init(a0p);
            }

            {
                EgoStdMat *p1860;
                void *a0p;
                r_2_1.p = D_01B1065C;
                r_5_1.p = (u8 *)EE_ADDR(0x01B00000);
                p1860 = (EgoStdMat *)(r_5_1.p + 0x1860);
                a0p = &msg;
                msg.part.obj = s0;
                msg.part.res = r_2_1.p;
                r_2_1.i = 3;
                msg.part.parent = s4;
                msg.part.transform = p1860;
                msg.part.heap = s5;
                msg.part.idx = r_2_1.i;
                func_01B0E298(a0p);
            }

            fp->state++;
        }
        break;

    case 22: {
        hv1_1 = (u8 *)EE_ADDR(0x01B00000);
        if (MsEffectCheckMotion(*(s32 *)(hv1_1 + 0x0580)) != 0) {
            CharacterTransform *s4;
            EgoIVec *s1;
            EgoVec *s0;
            EgoStdMat *s5;
            EgoVec *s3;
            EgoNode *s2;
            float f21;
            float f20;

            {
                Sub09A0 *p9a0 = &D_01B009A0;
                float f0 = 0.5f;
                u8 *hs4;
                u8 *hs5;
                void *a0p;
                f21 = 0.3f;
                p9a0->f30 = f0;
                hs4 = (u8 *)EE_ADDR(0x01B00000);
                msg.w[0] = p9a0;
                hs1 = (u8 *)EE_ADDR(0x01B00000);
                p9a0->f6C = f0;
                r_16_1 = (u8 *)EE_ADDR(0x01B00000);
                p9a0->f68 = f0;
                hs5 = (u8 *)EE_ADDR(0x01B00000);
                p9a0->f64 = f0;
                s0 = (EgoVec *)(r_16_1 + 0x1290);
                p9a0->f60 = f0;
                s1 = (EgoIVec *)(hs1 + 0x1040);
                p9a0->f38 = f0;
                s5 = (EgoStdMat *)(hs5 + 0x1470);
                p9a0->f34 = f0;
                s4 = (CharacterTransform *)(hs4 + 0x19B0);

                a0p = &msg;
                msg.w[1] = 0;
                msg.f[2] = f21;
                EgoBgVal_start_fade(a0p);
            }

            s3 = &s0[2];
            f20 = 1.0f;
            s2 = &D_01B00958;
            msg.w[0] = s3;
            msg.w[1] = s2;
            func_01B08E60(&msg);

            s3->v.w = f21;
            {
                void *a0p = &msg;
                s3->v.x = f20;
                s3->v.y = f20;
                s3->v.z = f20;
                msg.w[0] = s1;
                msg.w[1] = s2;
                func_01B09DA0(a0p);
            }

            s1->v.x = 0;
            s1->v.z = 0x8BB8;
            s1->v.y = 0;

            msg.w[0] = s0;
            msg.w[1] = s2;
            func_01B08E60(&msg);

            {
                float fm15 = -1.5f;
                void *a0p;
                a0p = &msg;
                msg.w[2] = s4;
                s0->v.x = fm15;
                msg.w[3] = s0;
                msg.w[4] = s1;
                s0->v.z = 0.0f;
                s0->v.w = f20;
                s0->v.y = f20;
                msg.w[0] = s5;
                msg.w[1] = s2;
                msg.w[5] = s3;
                func_01B0B2C0(a0p);
            }

            {
                EgoNode *s0b;
                struct HeapMgr *s1b;
                {
                    u8 *hs0;
                    void *v0;
                    void *a0p;
                    r_5_1.p = (u8 *)EE_ADDR(0x01B10000);
                    hs0 = (u8 *)EE_ADDR(0x01B00000);
                    v0 = *(void **)(r_5_1.p + 0x065C);
                    s0b = (EgoNode *)(hs0 + 0x0978);
                    s1b = &D_01B10630;
                    hv1_1 = D_01B02170;
                    r_5_1.i = 1;
                    msg.part.obj = (EgoNdPart *)hv1_1;
                    msg.part.transform = s5;
                    a0p = &msg;
                    msg.part.res = v0;
                    msg.part.parent = s0b;
                    msg.part.heap = s1b;
                    msg.part.idx = r_5_1.i;
                    func_01B0E298(a0p);
                }

                {
                    u8 *hv0 = (u8 *)EE_ADDR(0x01B00000);
                    void *a0p = &msg;
                    EgoIVec *p1070;
                    p1070 = (EgoIVec *)(hv0 + 0x1070);
                    msg.w[1] = s2;
                    msg.w[0] = p1070;
                    func_01B09DA0(a0p);
                }

                {
                    s32 v0_m3000;
                    void *a0p;
                    hv1_1 = (u8 *)&D_01B01070;
                    v0_m3000 = -0xBB8;
                    r_5_1.p = (u8 *)EE_ADDR(0x01B00000);
                    ((EgoIVec *)hv1_1)->v.x = 0;
                    r_5_1.p += 0x12C0;
                    ((EgoIVec *)hv1_1)->v.z = v0_m3000;
                    a0p = &msg;
                    ((EgoIVec *)hv1_1)->v.y = 0;
                    msg.w[0] = (EgoVec *)r_5_1.p;
                    msg.w[1] = s2;
                    func_01B08E60(a0p);
                }

                {
                    float f1 = 1.5f;
                    u8 *hv0 = (u8 *)EE_ADDR(0x01B00000);
                    float f0 = -1.0f;
                    EgoVec *p12c0;
                    u8 *hv1;
                    CharacterTransform *p1b10;
                    EgoIVec *p1070;
                    void *a0p;
                    p12c0 = (EgoVec *)(hv0 + 0x12C0);
                    hv1 = (u8 *)EE_ADDR(0x01B00000);
                    r_5_1.p = (u8 *)EE_ADDR(0x01B00000);
                    p12c0->v.x = f1;
                    p1b10 = (CharacterTransform *)(hv1 + 0x1B10);
                    p12c0->v.y = f0;
                    p1070 = (EgoIVec *)(r_5_1.p + 0x1070);
                    p12c0->v.w = f20;
                    a0p = &msg;
                    msg.w[3] = p12c0;
                    msg.w[1] = s2;
                    msg.w[2] = p1b10;
                    msg.w[4] = p1070;
                    msg.w[5] = s3;
                    p12c0->v.z = 0.0f;
                    r_2_1.p = &D_01B015C0;
                    msg.w[0] = r_2_1.p;
                    func_01B0B2C0(a0p);
                }

                {
                    u8 *hv1 = (u8 *)EE_ADDR(0x01B10000);
                    EgoNdPart *a1;
                    EgoStdMat *p15c0;
                    s32 one;
                    void *a0p;
                    r_5_1.p = (u8 *)EE_ADDR(0x01B00000);
                    r_2_1.p = *(void **)(hv1 + 0x065C);
                    a1 = (EgoNdPart *)(r_5_1.p + 0x2270);
                    msg.part.obj = a1;
                    p15c0 = &D_01B015C0_b;
                    one = 1;
                    a0p = &msg;
                    msg.part.parent = s0b;
                    msg.part.transform = p15c0;
                    msg.part.res = r_2_1.p;
                    msg.part.heap = s1b;
                    msg.part.idx = one;
                    func_01B0E298(a0p);
                }
            }

            MsEffectSetMotion(D_01B00580_b, 0xB4);
            fp->state++;
            fp->timer = 0;
        }
        break;
    }

    case 23:
        if (fp->timer >= 4) {
            Sub10A0 *s2 = &D_01B010A0;
            EgoNode *s1 = &D_01B00958;
            EgoStdMat *s4 = &D_01B01320;
            Sub10E0 *s3 = &D_01B010E0;
            EgoVec *s0 = &D_01B011D0;
            EgoNdPart *s5 = (EgoNdPart *)D_01B01C70;

            msg.w[0] = s2;
            msg.w[1] = s1;
            EgoChrAng_init(&msg);

            {
                u8 b = *(u8 *)&D_01B00580;
                msg.w[0] = s0;
                s2->b34 = b;
                msg.w[1] = s1;
                func_01B08E60(&msg);
            }

            {
                float f0 = 1.0f;
                float f1 = 0.6f;
                u8 *p730 = D_01B00730;
                s0->v.x = f0;
                s0->v.y = f0;
                s0->v.z = f0;
                s0->v.w = f1;
                msg.w[1] = s1;
                msg.w[2] = p730;
                msg.w[3] = s3;
                msg.w[4] = s2;
                msg.w[5] = s0;
                msg.w[0] = s4;
                func_01B0B2C0(&msg);
            }

            {
                void *a3 = D_01B1065C;
                EgoNode *p978 = &D_01B00978;
                struct HeapMgr *p630 = &D_01B10630;
                s4->order = 1;
                msg.part.obj = s5;
                msg.part.parent = p978;
                msg.part.transform = s4;
                msg.part.res = a3;
                msg.part.heap = p630;
                msg.part.idx = 2;
                func_01B0E298(&msg);
            }

            MsSetDamage(D_01B00580, -5, 0);
            {
                u32 st = fp->state;
                fp->timer = 0;
                fp->state = st + 1;
            }
        }
        break;

    case 24:
        if (fp->timer >= 16) {
            D_01B009A0.f6C = 1.0f;
            D_01B009A0.f68 = 1.0f;
            D_01B009A0.f64 = 1.0f;
            D_01B009A0.f60 = 1.0f;
            D_01B009A0.f38 = 1.0f;
            D_01B009A0.f34 = 1.0f;
            D_01B009A0.f30 = 1.0f;

            msg.w[0] = &D_01B009A0;
            msg.w[1] = 0;
            msg.f[2] = 0.05f;
            msg.f[3] = 1.0f;
            EgoBgVal_start_fade_with_threshold(&msg);

            MsEffectSetMotion(D_01B00580, 0xB5);
            fp->state++;
        }
        break;

    case 25:
        if (MsEffectCheckMotion(D_01B00580) != 0) {
            fp->state = 30;
            goto retry; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        break;

    case 30: {
        Sub0AD0 *s0 = &D_01B00AD0;
        s32 r = MsEffectSetMotion(D_01B00580, 0xB6);
        MsSetMove(D_01B00580, 1, s0->w74, 0.0f, r, 0, 0, 0.0f, 1.0f, 0.0f, 0.0f);
        fp->state++;
    } break;

    case 31:
        if (MsEffectCheckMotion(D_01B00580) != 0) {
            MsEffectSetMotion(D_01B00580, 0xB7);
            fp->state++;
        }
        break;

    case 32:
        if (MsEffectCheckMotion(D_01B00580) != 0) {
            fp->state = 10000;
            goto retry; /* DEBT(GOTO): preserve ee-gcc CFG */
        }
        break;

    case 10000:
        MsEffectEndMotion(D_01B00580, 0);
        call_f2f0(a0->task);
        break;
    }

    fp->timer++;
}
