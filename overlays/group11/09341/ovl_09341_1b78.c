/* PAL 0x01B01B78, container 09341. Effect state dispatcher. */
#include "common.h"
#include "ovl_resident.h"
#include "externs.h"

typedef struct {
    u8 pad00[0x18];
    u32 state; /* 0x18 */
    u8 pad1C[0x0C];
    s32 timer; /* 0x28 */
} OvlObj1B78;

typedef struct {
    void *w00;
    OvlObj1B78 *obj;
} OvlCtx1B78;

typedef struct {
    u8 pad00[0x20];
    float f20, f24, f28, f2C;
    float f30, f34, f38, f3C;
} ColorObj1B78;

typedef struct {
    u8 pad00[0x20];
    float f20, f24, f28, f2C;
} VecObj1B78;

typedef struct {
    u8 pad00[0x70];
    s32 w70;
} SubA60;

typedef struct {
    u8 pad00[0x44];
    u8 b44;
} SubB00;

typedef struct { u8 dummy; } ObjCT;
typedef struct { u8 dummy; } ObjET;
typedef struct { u8 dummy; } ObjPT;

typedef struct {
    ObjET *obj;
    void *p9d8;
    ObjCT *node;
    ObjPT *deec;
    void *dec0;
    s32 flag;
} MsgBB18;

typedef union {
    void *p;
    u8 *b;
    u32 u;
    float f;
} Slot1B78;

typedef struct {
    void *w0;
    void *w1;
    u32 w2;
    u8 b12;
} InitMsg1B78;

extern void *D_01B00578_b;
extern void *D_01B00578_c;
extern u8 D_01B00730[];
extern u32 D_01B009F4;
extern ColorObj1B78 D_01B00A00;
extern SubA60 D_01B00A60;
extern u8 D_01B00BE0[3][0x150];
extern u8 D_01B010D0[];
extern u8 D_01B01240[];
extern ObjPT *D_01B0DEEC;

extern void EgoChrMat2_init(void *);
extern void EgoChrOvr_set_fade_range(void *);
extern void EgoChrOvr_build_mdc(void *);
extern void EgoChrOvr_set_tex_mode(void *);
extern void EgoChrOvr_set_blend_params(void *);
extern void EgoChrOvr_start_alpha_fade(void *);
extern void EgoChrOvr_enable(void *);
extern void EgoChrOvr_init(void *);
extern void EgoFlash_init(void *);
extern void EgoFlash_start_fade_and_detach(void *);
extern void func_01B04798(void *);
extern void func_01B04AE0(void *);
extern void func_01B04BC0(void *);
extern void func_01B04FB0(void *);
extern void func_01B05020(void *);
extern void func_01B050C0(void *);
extern void func_01B07DC0(void *);
extern void func_01B08290(void *);
extern void func_01B08D00(void *);
extern void func_01B099B8(void *);
extern void func_01B0B270(void *);
extern void func_01B0B2A8(void *);
extern void func_01B0BB18(void *);
extern void EgoListItm_unlink(void *);

static __inline__ void call_2a28(void *p) { void *m = p; EgoChrOvr_enable(&m); }
static __inline__ void call_50c0(void *p) { void *m = p; func_01B050C0(&m); }
static __inline__ void call_cb70(void *p) { void *m = p; EgoListItm_unlink(&m); }

void ego_chr_ovr_death_scene_task(OvlCtx1B78 *ctx)
{
    u8 *r_3_1;
    u8 *r_2_1;
    union {
        Slot1B78 w[12];
        InitMsg1B78 init;
        struct {
            Slot1B78 pad0[4];
            Slot1B78 w1[7];
        } s1;
        struct {
            Slot1B78 pad0[8];
            Slot1B78 w2[2];
        } s2;
    } msg;
    OvlObj1B78 *obj = ctx->obj;

again:
    switch (obj->state) {
    case 0: {
        Slot1B78 *p1;
        SubA60 *pA60 = &D_01B00A60;
        u8 *p9b8 = D_01B009B8;
        SubB00 *pB00;
        u8 *p1240;
        u8 *p1300;
        void *a0p;
        s32 one = 1;
        pB00 = (SubB00 *)EE_ADDR(0x01B00000);
        p1240 = (u8 *)EE_ADDR(0x01B00000);
        p1300 = (u8 *)EE_ADDR(0x01B00000);
        p1240 += 0x1240;
        pB00 = (SubB00 *)((u8 *)pB00 + 0xB00);
        p1300 += 0x1300;
        msg.init.w2 = 0x14;
        msg.init.w0 = pA60;
        a0p = &msg;
        msg.init.w1 = p9b8;
        msg.init.b12 = one;
        func_01B05020(a0p);

        pA60->w70 = one;
        msg.w[0].p = pA60;
        msg.w[1].u = 0;
        func_01B04798(&msg);

        msg.w[0].p = p1300;
        msg.w[1].p = p9b8;
        msg.w[2].p = pA60;
        EgoChrMat2_init(&msg);

        msg.w[0].p = p1240;
        msg.w[1].p = D_01B009D8;
        msg.w[2].p = pA60;
        msg.w[3].p = p1300;
        EgoChrOvr_init(&msg);

        p1 = msg.s1.w1;
        msg.s1.w1[1].u = D_01B009F4;
        p1[2].u = 0x000F0000;
        p1[3].u = 0x000BB800;
        p1[6].u = one;
        msg.s1.w1[0].p = p1240;
        p1[4].u = one;
        msg.s1.w1[5].u = 0;
        EgoChrOvr_build_mdc(p1);

        {
            s32 a1 = 2;
            void *ret;
            s32 k2;
            r_3_1 = (u8 *)EE_ADDR(0x01B00000);
            ret = op_oef2_a_get(*(void **)(r_3_1 + 0x578), a1, 6);
            k2 = 2;
            a0p = &msg;
            msg.w[1].u = k2;
            msg.w[2].p = ret;
            msg.w[0].p = p1240;
            EgoChrOvr_set_tex_mode(a0p);
        }

        msg.w[1].p = op_oef2_a_get(D_01B00578_b, 3, 6);
        msg.w[0].p = p1240;
        EgoChrOvr_set_blend_params(&msg);

        call_2a28(p1240);

        msg.w[0].p = &D_01B00A00;
        msg.w[1].p = D_01B009D8;
        EgoFlash_init(&msg);

        msg.w[0].p = pB00;
        msg.w[1].p = p9b8;
        msg.w[2].p = pA60;
        func_01B08290(&msg);

        {
            void *d578;
            u8 *h11d0;
            msg.w[1].p = p9b8;
            d578 = D_01B00578_c;
            h11d0 = (u8 *)EE_ADDR(0x01B00000);
            r_2_1 = (u8 *)EE_ADDR(0x01B00000);
            msg.w[3].p = pB00;
            r_2_1 += 0x790;
            msg.w[4].p = d578;
            msg.w[2].p = r_2_1;
            h11d0 += 0x11D0;
            pB00->b44 = 0;
            a0p = &msg;
            msg.w[0].p = h11d0;
            msg.w[5].u = 0;
            func_01B0B2A8(a0p);

            msg.w[0].p = h11d0;
            msg.w[1].u = 0;
            func_01B0B270(&msg);
        }

        obj->state = 10;
        goto again; /* DEBT(GOTO): tail-retry switch without loop.c invariant hoisting */
    }

    case 10: {
        msg.w[0].p = &D_01B00A60;
        msg.w[1].u = 0x10751051;
        func_01B04BC0(&msg);

        {
            float f255 = 255.0f;
            ColorObj1B78 *pa00 = &D_01B00A00;
            float fz = 0.0f;
            float f128 = 128.0f;
            pa00->f28 = f255;
            pa00->f24 = f255;
            pa00->f20 = f255;
            pa00->f2C = f128;
            pa00->f38 = fz;
            pa00->f34 = fz;
            pa00->f30 = fz;
            pa00->f3C = f128;
            msg.w[0].p = pa00;
            msg.w[1].f = 0.05f;
            msg.w[2].u = 1;
            EgoFlash_start_fade_and_detach(&msg);
        }

        obj->state++;
        break;
    }

    case 11:
        msg.w[0].p = &D_01B00A60;
        func_01B04AE0(&msg);
        if (msg.w[1].u != 0) {
            u32 v0 = 0x10750000;
            Slot1B78 *a0p;
            a0p = msg.s1.w1;
            v0 |= 0x1053;
            msg.s1.w1[0].p = &D_01B00A60;
            a0p[1].u = v0;
            func_01B04BC0(a0p);
            obj->state = 20;
            obj->timer = 0;
            goto again; /* DEBT(GOTO): tail-retry switch without loop.c invariant hoisting */
        }
        break;

    case 20: {
        Slot1B78 *p1;
        VecObj1B78 *p1210;
        u8 *pS2;
        VecObj1B78 *pBB0;
        u8 *p9b8;
        u8 *pBE0;
        u8 *pE80;
        SubB00 *pB00;
        float f1;
        void *a0p;
        if (obj->timer < 20) {
            break;
        }
        p1210 = (VecObj1B78 *)EE_ADDR(0x01B00000);
        p9b8 = (u8 *)EE_ADDR(0x01B00000);
        p1210 = (VecObj1B78 *)((u8 *)p1210 + 0x1210);
        p1 = msg.s1.w1;
        p9b8 += 0x9B8;
        msg.s1.w1[0].p = p1210;
        pS2 = (u8 *)EE_ADDR(0x01B00000);
        pBB0 = (VecObj1B78 *)EE_ADDR(0x01B00000);
        pBE0 = (u8 *)EE_ADDR(0x01B00000);
        pB00 = (SubB00 *)EE_ADDR(0x01B00000);
        pBB0 = (VecObj1B78 *)((u8 *)pBB0 + 0xBB0);
        pBE0 += 0xBE0;
        pS2 += 0xA60;
        pB00 = (SubB00 *)((u8 *)pB00 + 0xB00);
        p1[1].p = p9b8;
        func_01B08D00(p1);

        pE80 = pBE0 + 0x2A0;
        {
            float *pf20 = &p1210->f20;
            msg.s1.w1[0].p = pS2;
            msg.s1.w1[1].p = pf20;
            func_01B04FB0(p1);
        }

        f1 = 1.0f;
        {
            u8 *h790 = (u8 *)EE_ADDR(0x01B00000);
            msg.s1.w1[3].p = pB00;
            msg.s1.w1[0].p = pE80;
            h790 += 0x790;
            p1[2].p = h790;
            msg.s1.w1[4].p = p1210;
            r_3_1 = D_01B00730;
            a0p = p1;
            p1[5].p = r_3_1;
            p1[1].p = p9b8;
            func_01B099B8(a0p);
        }

        pS2 = (u8 *)(pBB0 - 2);
        msg.s1.w1[0].p = pBB0;
        p1[1].p = p9b8;
        func_01B07DC0(p1);
        pBB0->f20 = 0.0f;
        pBB0->f24 = -10.0f;
        pBB0->f28 = -10.0f;
        pBB0->f2C = f1;

        msg.s1.w1[0].p = pS2;
        p1[1].p = p9b8;
        func_01B07DC0(p1);
        {
            float f2 = 2.0f;
            u8 *h760;
            h760 = (u8 *)EE_ADDR(0x01B00000);
            ((VecObj1B78 *)pS2)->f28 = f1;
            h760 += 0x760;
            ((VecObj1B78 *)pS2)->f2C = f2;
            a0p = p1;
            ((void **)p1)[1] = p9b8;
            ((void **)msg.s1.w1)[2] = pE80;
            ((void **)msg.s1.w1)[3] = pBB0;
            ((void **)p1)[4] = h760;
            msg.s1.w1[5].p = pS2;
            ((VecObj1B78 *)pS2)->f24 = f1;
            ((VecObj1B78 *)pS2)->f20 = f1;
            msg.s1.w1[0].p = pBE0;
            func_01B099B8(a0p);
        }

        {
            ObjPT *deec;
            u8 *h3;
            u8 *h4;
            deec = D_01B0DEEC;
            r_2_1 = D_01B009D8;
            h3 = (u8 *)EE_ADDR(0x01B00000);
            h4 = (u8 *)EE_ADDR(0x01B10000);
            h3 += 0xFD0;
            h4 -= 0x2140;
            msg.s1.w1[0].p = h3;
            a0p = p1;
            p1[1].p = r_2_1;
            msg.s1.w1[2].p = pBE0;
            msg.s1.w1[3].p = deec;
            p1[4].p = h4;
            msg.s1.w1[5].u = 0;
            func_01B0BB18(a0p);
        }

        {
            u8 *h1240 = (u8 *)EE_ADDR(0x01B00000);
            float f100;
            float f200;
            float fm2000;
            float fm4;
            f100 = 100.0f;
            f200 = 200.0f;
            h1240 += 0x1240;
            fm2000 = -2000.0f;
            a0p = p1;
            fm4 = -4.0f;
            msg.s1.w1[0].p = h1240;
            p1[1].f = f100;
            p1[2].f = f200;
            p1[3].f = fm2000;
            p1[4].f = fm4;
            EgoChrOvr_set_fade_range(a0p);
        }

        obj->timer = 0;
        obj->state++;
        break;
    }

    case 21: {
        Slot1B78 *p1;
        VecObj1B78 *pBB0;
        VecObj1B78 *pB80;
        u8 *p9b8;
        u8 *pD30;
        u8 *pE80;
        u8 *p10D0;
        void *a0p;
        if (obj->timer < 125) {
            break;
        }
        pBB0 = (VecObj1B78 *)EE_ADDR(0x01B00000);
        p9b8 = (u8 *)EE_ADDR(0x01B00000);
        pBB0 = (VecObj1B78 *)((u8 *)pBB0 + 0xBB0);
        p1 = msg.s1.w1;
        pB80 = pBB0 - 1;
        p9b8 += 0x9B8;
        msg.s1.w1[0].p = pB80;
        pD30 = D_01B00BE0[1];
        p10D0 = D_01B010D0;
        a0p = p1;
        p1[1].p = p9b8;
        pE80 = pD30 + 0x150;
        func_01B07DC0(a0p);
        {
            float f1_21 = 1.0f;
            u8 *h760;
            float f325;
            h760 = (u8 *)EE_ADDR(0x01B00000);
            f325 = 0.325f;
            h760 += 0x760;
            pB80->f28 = f1_21;
            a0p = p1;
            pB80->f2C = f325;
            p1[1].p = p9b8;
            msg.s1.w1[2].p = pE80;
            msg.s1.w1[3].p = pBB0;
            p1[4].p = h760;
            msg.s1.w1[5].p = pB80;
            pB80->f24 = f1_21;
            pB80->f20 = f1_21;
            msg.s1.w1[0].p = pD30;
            func_01B099B8(a0p);
        }

        {
            MsgBB18 *m = (MsgBB18 *)p1;
            ((MsgBB18 *)msg.s1.w1)->obj = (ObjET *)p10D0;
            m->p9d8 = D_01B009D8;
            ((MsgBB18 *)msg.s1.w1)->node = (ObjCT *)pD30;
            ((MsgBB18 *)msg.s1.w1)->deec = D_01B0DEEC;
            m->dec0 = D_01B0DEC0;
            m->flag = 1;
            func_01B0BB18(m);
        }

        msg.s1.w1[0].p = D_01B01240;
        p1[1].u = 0x78;
        p1[2].u = 0x10;
        EgoChrOvr_start_alpha_fade(p1);

        obj->state++;
        break;
    }

    case 22: {
        Slot1B78 *p1 = msg.s1.w1;
        msg.s1.w1[0].p = &D_01B00A60;
        func_01B04AE0(p1);
        if (msg.s1.w1[1].u != 0) {
            u32 v0 = 0x10750000;
            Slot1B78 *a0p;
            a0p = msg.s2.w2;
            v0 |= 0x1054;
            msg.s2.w2[0].p = &D_01B00A60;
            a0p[1].u = v0;
            func_01B04BC0(a0p);
            obj->state++;
        }
        break;
    }

    case 23:
        if (obj->timer >= 210) {
            obj->state = 10000;
            goto again; /* DEBT(GOTO): tail-retry switch without loop.c invariant hoisting */
        }
        break;

    case 10000:
        call_50c0(&D_01B00A60);
        call_cb70(ctx->w00);
        break;
    }

    obj->timer++;
}
