#ifndef FFX_V6_H
#define FFX_V6_H

/* Fog of the effects, start points of particles, globals of op, and functions of particle, op, yi, abm and chr. */

#include "common.h"
#include "ffx/types.h"
#include "ffx/script_slot.h"
#include "ffx/globals.h"
#include "ffx/funcs.h"

void sceVu0AddVector(Vec4 *dst, const Vec4 *lhs, const Vec4 *rhs);

void pppDeletePObject(ScriptWork *o);

/* pppCallSlotCallback passes the argument to the callback of the object's class. */
typedef struct ParticleCallbackKey {
    s32 frameTime;
    int argument;
} ParticleCallbackKey;

extern char g_OpusForcedDrawShutDownMsg[]; /* "\n(op)\tshut down\tet forced draw !!!\n\n" */

extern char g_SaDecodeAssertZeroStr[]; /* "0" */
extern char g_SaDecodeSrcFileName[]; /* "decode.c" */

void SndStandbyBattleStream(sptr a, sptr b);
/* DEBT(CAST): the callers in op_2931B0.c treat SndStandbyBattleStream as returning int (v0 stays reserved
 * after the call) */
#define V6_D76F0(a, b) (EE_PROTO(int (*)(sptr, sptr), SndStandbyBattleStream)(a, b))

extern char g_OpEtEffOffSignalFmt[]; /* "(op)\tet_eff_off_signal:id(%x)\n" */
extern char g_OpEtEffSendCommonSignalFmt[]; /* "(op)\tet_eff_send_common_signal:id(0x%x),signal(0x%x)\n" */
extern char g_OpEtEffSendCommonAndSignalFmt[]; /* "(op)\tet_eff_send_common_andsignal:id(0x%x),signal(0x%x)\n" */

/* Fog of the effect models. A curve gives a value for the depth, limited to min..max. The flags of a draw request select
 * a real curve or its constant (opMdTransform). op_fog_param_set makes the fog curve as yiRender_setfogparam does. */
typedef struct OpFogCurve {
    float slope, min, offset, max;
} OpFogCurve;

typedef struct OpFogParam {
    u8 color[3];
    u8 pad3;
    float nearDepth, farDepth, amount; /* yiGetFogParam */
    OpFogCurve fog;
    OpFogCurve colorScale;
    OpFogCurve constantFog;
    OpFogCurve constantScale;
} OpFogParam;
extern OpFogParam g_OpFogParam;

void yiGetFogParam(float *x, float *y, float *z);
void yiGetFogColor(int *v);

void abmap_state_lerp_radius(void);
void AbmapState_MovingToTarget(void);

struct Chr;
int Ch_CheckHandle(struct Chr *chr);

struct U4WrapKey;
void pppDrawFilterScrollStep(ScriptWork *base, struct U4WrapKey *k, T6_PrEnt *ctx);
void pppDrawFilterPacket(void *base, struct U4WrapKey *k, T6_PrEnt *ctx);

extern char g_OpEtBattleEffectFreeMsg[]; /* "(op)\top_et_battle_effect_free( battle end )\n" */
void opus_change_chrhd_battle_to_ffx(void);
void op_et_battle_init(struct Oef2Hdr *effect);

extern PppPropOps g_pppPropOps[];

/* Shared packet buffer: opu_run_battle_host lends the cursor to a pool without a buffer of its own. */
extern u8 *g_OpEffectPacketBufPtr;
extern EE_PTR(u8) g_OpEffectPacketCursor;
extern u8 *g_OpEffectPacketEnd;

/* The execution lists of a pool, by the functions that run them */
enum {
    OPUS_LIST_BEFORE = 0, /* op_effect_run_before */
    OPUS_LIST_AFTER = 1,  /* op_effect_run_after */
    OPUS_LIST_BATTLE = 2  /* opu_run_battle_host */
};
void opu_main_host(u16 poolIndex, u8 list);

/* The kind of an effect, in the top four bits of its key (OpEffectStatus.key). With 0 there the battle is told when the effect ends.
 * The names are from the messages of opu_et_end. */
#define EFFECT_KEY_TYPE 0xF0000000
#define EFFECT_KEY_WEAPON 0x30000000
#define EFFECT_KEY_BIND 0x40000000
#define EFFECT_KEY_BIND2 0x50000000

/* Effect files that g_OpusHandlePool holds: resources and weapon */
enum { OP_MONSTER_FILES = 8, OP_WEAPON_FILES = 4 };

/* Size of g_OpuEtHeapBuf, the heap of pool 0 */
enum { OPUS_HEAP_SIZE = 0x60000 };

int Ch_IdGetEffectTable(Chr *c);
extern char g_OpuBind2NoGroundIdFmt[]; /* "(op)\topu_bind2\t\tno ground id(%d)\n" */
void func_002EA328(int a) __attribute__((noreturn)); /* exit() */
void DebugPrintf(char *fmt, ...); /* debug print */

typedef struct EvPointSpawn {
    s32 frameTime;
    s16 groupIndex;
    ParticlePointBurst burst;
    u8 pad9[3];
    ScriptWorkRef destination;
} EvPointSpawn;

typedef struct PointSpawnState {
    u16 index;
    u16 delay;
} PointSpawnState;

enum { OP_PARTICLE_SLOTS = 0x100 };
/* Zero marks a free slot, otherwise the key combines resource index and serial. */
extern int g_OpPartSlotKeys[OP_PARTICLE_SLOTS];
extern Slot80 g_OpPartSlots[OP_PARTICLE_SLOTS];
extern u8 g_OpPartHeapBuf[];


int opus_get_weapon_index_by_chrid(int v);

int yiDObjToOMD(sptr a, int b); /* defined in yi_171EF0.c */
void op_unit_m_scale(void *m, float a);
void *opus_local_get(ScriptThread *th, ScriptSub *sub);
u16 *ope_md(ScriptThread *thread, u16 *op);

void KeVecAddRandom(float *v, float *d, int mode);
void KeVecScaleRandom(float *v, float *d, int mode);
struct T6_PSysB;
void pppDrawShapeFieldCameraEmit(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx);
void pppDrawShapeFieldCameraRender(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx, struct T6_PSysB *s);

void pppShapeCameraDisPosEmit(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx);
void pppDrawShapeCameraDisPosRender(ScriptWork *o, PtEmitterB *k, T6_PrEnt *ctx, struct T6_PSysB *s);
void pppShapeCameraDisPosStep(PtEmitterB *e, PtOwnerB *o);

struct T6_PSysW;
void pppDrawShapeFieldEmit(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx);
void pppDrawShapeFieldRender(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx, struct T6_PSysW *s);
void pppDrawShapeFieldRevEmit(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx);
void pppDrawShapeFieldRevRender(ScriptWork *o, PtEmitter *k, T6_PrEnt *ctx, struct T6_PSysW *s);
void pppShapeFieldRevStep(PtEmitter *e, PtOwner *o);
void pppDrawShapeFieldStep(PtEmitter *e, PtOwner *o);

/* The color of a character and the color of its status, in battle also for its two weapons. */
void opus_chara_rgba_set(Chr *chr, int rgba, s32 inBattle);
void opus_chara_status_rgb_set(Chr *chr, s32 inBattle);
extern s8 g_OpEtAstatusChangeOffFmt;

#endif
