#ifndef FFX_RCEF_OBJ_H
#define FFX_RCEF_OBJ_H

/* The effect objects of rc (rcef): object, colour change, shake, blur, main work. */

#include "ffx/types.h"

typedef struct RcefPar {
    u32 flags;
    EE_PTR(FpPdtTbl) tbl;
    s32 idx;
    EE_PTR(FpPdtEntry) entry;
    Slot80 part;
    EE_PTR(void) mtx;
    EE_PTR(float) scale;
    EE_PTR(float) rgba;
    u8 pad9C[4];
    float sx, sy, sz;
    int wAC;
} RcefPar;

/* Cleared by rcefModelInit, then submitted by rcefObjDrawModel. */
typedef struct RcefDrawObj {
    u32 flags;
    EE_PTR(int) model;
    u8 pad08[8];
    OpMdDrawBlock draw;
    EE_PTR(float) matrix;
    EE_PTR(float) color;
    u8 pad88[8];
    float transformed[4][4];
} RcefDrawObj;

/* rcefObjNew allocates one 0x490-byte scene node per scheduled effect. */
typedef struct RcefObj {
    W3Task task;
    u32 flagsBC;
    EE_PTR(struct RcefObj) parent;
    EE_PTR(struct RcefObj) firstChild;
    EE_PTR(struct RcefObj) prevSibling;
    EE_PTR(struct RcefObj) nextSibling;
    float pos[4];               /* 0x0D0 */
    float vel[4];
    float acc[4];
    float rot[4];               /* 0x100 */
    float rot_vel[4];
    float rot_acc[4];
    float scale[4];             /* 0x130 */
    float scale_vel[4];
    float scale_acc[4];
    float particleScale[4];     /* 0x160 */
    float rgba[4];
    float rgba_vel[4];
    float rgba_acc[4];
    u8 pad1A0[0x10];
    float localMatrix[16];      /* 0x1B0 */
    float worldMatrix[16];      /* 0x1F0 */
    Vec4 parentMatrix[4];     /* 0x230 */
    int character;
    int optPos;
    u8 pad278[8];
    RcefPar particle;           /* 0x280 */
    RcefAnimation animation;    /* 0x330 */
    RcefDrawObj draw;           /* 0x3C0 */
} RcefObj;

typedef struct RcefColorTransition {
    s32 mode;
    u8 pad1C4[12];
    Vec4 start;
    Vec4 end;
    s32 duration;
    s32 elapsed;
    u8 drawArgs[2];
    u8 pad1FA[2];
    s32 active;
    s32 manual;
} RcefColorTransition;

typedef struct RcefShake {
    s32 mode;
    float phaseStep;
    s32 duration;
    s32 elapsed;
    s32 amplitude;
    s32 randomRange;
    float phase;
    s32 active;
} RcefShake;

typedef struct RcefBlur {
    s32 mode;
    s32 intensity;
    s32 duration;
    s32 elapsed;
    s32 active;
} RcefBlur;

/* Resident rcef effect-runtime context at 0x00313CB0 (0x240 bytes, see rcefMainInit). */
typedef struct RcefMainCtx {
    s32 state;              /* 0x000 */
    s32 eff_id;             /* 0x004 (g_RcefMainEffId) */
    EE_PTR(struct Oef2Hdr) res;              /* 0x008 (g_RcefMainEffResource): embedded resource payload + 0x10 */
    EE_PTR(u8) drawBuffer;              /* 0x00C */
    EE_PTR(HeapMgr) heap;          /* 0x010 */
    s32 par_count;          /* 0x014 */
    EE_PTR(EePtr) par_tbl;         /* 0x018 */
    RcefTaskCtrl sched;          /* 0x01C (g_RcefTaskSched, 0x17C bytes) */
    s32 caster;             /* 0x198 (g_RcefMainCaster): MsGetEff2Chr(eff_id) */
    s32 target_count;       /* 0x19C */
    s32 targets[8];         /* 0x1A0 */
    RcefColorTransition color; /* 0x1C0 */
    RcefShake shake;        /* 0x204 */
    RcefBlur blur;          /* 0x224 */
    s32 frame;              /* 0x238 */
    s32 unk23C;
} RcefMainCtx;

extern RcefMainCtx g_RcefMainCtx;

void rcefWorkSetFromVf00(RcefMainCtx *ctx, const Vec4 *target, s32 duration);
void rcefWorkSet(RcefMainCtx *ctx, const Vec4 *from, const Vec4 *to, s32 duration);
void rcefWorkSwap(RcefMainCtx *ctx);
void rcefColorUpdate(RcefMainCtx *ctx);

#endif
