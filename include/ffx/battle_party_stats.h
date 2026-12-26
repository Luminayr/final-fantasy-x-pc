#ifndef FFX_U2_H
#define FFX_U2_H

/* The values from which MsSetSaveParam makes the stats of a party member (PartyStatBlock), texts of the debug display, and
 * functions of battle, menu and chr. */

#include "common.h"
#include "ffx/types.h"
#include "ffx/globals.h"
#include "ffx/funcs.h"

int MsGetChrDir(int id, float *out);
float rcefAngleWrap(float a);
float acosf(float a); /* newlib libm acosf wrapper (wf_acos.c, name "acosf") */

int MsCameraFindTopSlot(int id);

int MsSystemMessageOpen(int a);

int MsThreatProcess(int id, BtlChr *c);

extern char g_MsRegMotionMemLabel[]; /* "regmot", name of the block for user_malloc */
void Ch_RegMotionEntryCache(void *h);
void Ch_RegMotionSetup(void *data);
void MsRegMotionReadDone(CdReadRequest *req);

int MsDeathEffectStart(int id, int kind);
int MsGetRndChr(int id, int b);
int MsGetCommandUse(int id, int k);
extern s8 g_BtlDebugAlwaysCrit;
extern s8 g_BtlDebugNoCost;
extern s8 g_BtlDebugFreeMp;

int MsChrUnableToAct(int n);
void MsAtelRequestAdd(int a, int b, int c, int d);
int MsAtelRequestExe(int controller, int source, int tag, int flags, Actor *caller, int *sameActor);
void MsClearBodyHitBits(s32 h);

int MsBtlReadCueRegistWeapon(int p);
void MsBtlReadCueRegist(int a, int b, int c, int d, int e);
void TOBtlInitTidusLimitWindow(void);
void TOBtlOpenTidusLimitWindow(int kind);
void TOBtlInitAuronLimitWindow(void);
void TOBtlOpenAuronLimitWindow(int kind);
void TOBtlInitLuluLimitWindow(void);
void TOBtlOpenLuluLimitWindow(int commandId);

int MsSetChrTarget(int id, int mask);

int MsDamageCheckDeath(int a, int b, int c, int d);
void MsSubHP(int a, BtlChr *c, int n, int x, int y, int flags, int z);

/* format strings of the debug overlay */
extern char g_MsDebugStatusPhaseFmt[];
extern char g_MsDebugStatusSoundFmt[];
extern char g_MsDebugStatusVsFmt[];
extern char g_MsDebugStatusYoujinbouFmt[];
extern char g_MsDebugStatusMotionFmt[];
extern char g_MsDebugStatusEventFmt[];
extern char g_MsDebugStatusEffectStateFmt[];
extern char g_MsDebugStatusChrFlagsFmt[];
extern char g_MsDebugStatusReadFmt[];
extern char g_MsDebugStatusCounterFmt[];
int MsSEPtransCheckWave(void);
int MsGetEndBattleStatus(int a);
int SndSqsIopSoundErrorStatus(void);
int MsGetSummonEnergy(int a);
int MsCheckChrMotionAll(int a);

int MsAtelRequestCancel(int a, int b, int c);
void MsMoveChrOne(int id);

void Ch_NeckSetTarget(Chr *chr, Chr *target);

/* MsGetChrAbilityMap fills the first ten values. The remaining four
 * correspond to the damage modifiers in the auto-ability percentage table. */
typedef union PartyStatBlock {
    struct {
        s32 stats[8];
        s32 maxHp;
        s32 maxMp;
        s32 physicalBoost;
        s32 magicBoost;
        s32 physicalReduction;
        s32 magicReduction;
    } fields;
    s32 values[14];
} PartyStatBlock;

extern s32 g_MsFieldItemTable0Size; /* sizes and buffers of two resident files loaded by MsFieldItemRead */
extern s32 g_MsFieldItemTable1Size;
extern char g_MsFieldItemMemLabel[];
extern char g_MsFieldItemWeaponMemLabel[];

extern char g_MsDirectCommandFmt[];
extern s8 g_BtlAutoOff;
void MsReturnParty(void);

int Ch_ModelPurgePacket(Chr *c, int a);

int MsOrderKey(int id);
int MsCheckChrTouch(int id, BtlChr *c);
void msSetChrWeight(Chr **p, float v);

u8 *MsGetTargetList(int id, int *n);
int MsGetChrLinkSet(int id, int mask);

void MsStatusEffect(int id, BtlChr *c, BattleStatusEffect *e, int on, s32 *w);
int MsGetColorStatus(int id);
void op_et_astatus_effect_change(Chr *chr, int v);

extern char g_MsReadWeaponMemLabel[];
void MsCDreadWeaponDone(CdReadRequest *req);
void *MsGetReelEntry(u32 i);

u16 *MsSaveItemTypeBuffer(int *n);
int MsGetCursorTarget(int id, int kind, BattleActionData *t, int k, int arg);
int MsGetRandomGroupTarget(int r);


#endif
