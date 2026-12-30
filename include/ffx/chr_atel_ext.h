#ifndef FFX_S1_H
#define FFX_S1_H

#include "ffx/types.h"

int MsEventEffectStart(int v);
int Atel_EffectIdlePoll(int id); /* id is unused, like Atel_EffectEndPoll it takes an effect id */

void AtelMovieReleaseBuffers(int v);

extern u8 g_AtelSystemEventLevelsType1[ATEL_SYSTEM_EVENT_COUNT] FFX_EE_ALIGN(8);
extern u8 g_AtelSystemEventLevelsType2[ATEL_SYSTEM_EVENT_COUNT];
extern u8 g_AtelSystemEventLevelsType5[ATEL_SYSTEM_EVENT_COUNT] FFX_EE_ALIGN(8);
extern AtelSystemEntries g_AtelSystemEntriesDefault;
extern AtelSystemEntries g_AtelSystemEntriesType2;
extern AtelSystemEntries g_AtelSystemEntriesType5;
extern AtelSystemEntries g_AtelSystemEntriesType6;

extern char g_SaveProductCodeUS[];
extern char g_SaveProductCodeSces50492[] FFX_EE_ALIGN(8);
extern char g_SaveProductCodeSces50491[];
extern char g_SaveProductCodeSces50493[] FFX_EE_ALIGN(8);
extern char g_SaveProductCodeSces50494[];
extern char g_SaveProductCodeSces50490[] FFX_EE_ALIGN(8);
extern char g_SaveProductCodeSlps25088[];


void Atel_SetPartyMask(void);
void Atel_RestoreLights(void);
void TkSetVibrateMaskBit(int a, int b);
void AtelResetForSoftReset(void);
void AtelResetForGameOver(void);
void Atel_SetRunInBattle(void);
void AtelEventRegistFootInfo(ScrBlobQ *p);
void AtelRegistBattleEndEffect(s32 a, s32 b);
void Atel_BattleEndMapStart(int a);
void AtelRegistBattleEndDone(int a);
void AtelWalkCallbackQueStub(int a);

void Sg_GlobalSetWind(float, float, float);

extern char g_AtelStrMovieInitRdy2[];
extern char g_AtelStrMovieInitWait[] FFX_EE_ALIGN(8);
extern char g_AtelStrMovieInitSaTask[];
extern char g_AtelStrMovieInitMalloc1[] FFX_EE_ALIGN(8);
extern char g_AtelStrMovieInitMalloc1Done[] FFX_EE_ALIGN(8);
extern char g_AtelStrMovieInitMalloc2[] FFX_EE_ALIGN(8);
extern char g_AtelStrMovieInitMalloc2Done[] FFX_EE_ALIGN(8);
extern char g_AtelStrMovieInitChange[] FFX_EE_ALIGN(8);
extern s32 g_AtelMovieCdSize;
void MovieGetCdFileInfo(int a, int *b, int *c);
s32 TkCdSize(int group, int file);
int sa_task_buff_size_get(int a);
s32 MovieCalcMemWorkSize(const MovieHeader *header);
int yiFieldTexReadNB(int a);

int yiFieldObjReadNB(int a, int b);

void yiPopRenderState();

void Yn_GuideMapSetMapNo(s32 v);

void AtelRecoverPreBgPage(void);

void AtelSetGuideMapFlag(void);

extern s32 g_AtelBattleGuideMapNo;

extern s32 g_AtelBattleDrawMask;

extern FieldParticleSnapshot g_AtelBattleFieldParticles;

extern s32 g_AtelBattleEndSepGroup;

int AtelGetSepGroupMask(void);

void AtelEventKickBGSep(ScrBlobQ *p, int flag);

#endif
