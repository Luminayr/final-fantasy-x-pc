#ifndef FFX_R1_H
#define FFX_R1_H

/* The state in which atel plays a movie (task, buffer), the context of a task of sa, and a few functions of chr,
 * atel, battle, abm and sa. */

#include "common.h"
#include "ffx/types.h"
#include "ffx/globals.h"
#include "ffx/funcs.h"

/* thread context slot of the task scheduler in sa/, size 0x1310 */
typedef struct Ctx171 {
    u8 pad0[0xB0];
    u_long128 entry; /* 0 = slot free */
} Ctx171;

void Ch_MotionCancel(Chr *c);
void Chr_LoadMotionGroup(int v);
int Ch_ReadEventMgrp(int v);

extern AtelBattleEndStatus g_AtelBattleEndStatus;
extern u8 g_TkVibrateVolume0;
extern u8 g_TkVibrateVolume1;
void Ch_NeckSetTargetCamera(Chr *c);
int MsScreenCheckShake(u32 v);
int Ch_CheckHandle(Chr *chr);

#ifdef FFX_Q2_H
/* table indices clamped to the table size */
static inline int AtelShapeIndex(int i)
{
    if (i >= 0) {
        if (i >= 0x80) {
            return 0x7F;
        }
        return i;
    }
    return 0;
}

static inline int RumbleSlotIndex(int i)
{
    if (i >= 0) {
        if (i >= 8) {
            return 7;
        }
        return i;
    }
    return 0;
}

#define ATEL_SHAPE(i) (&atelShapeSlots[AtelShapeIndex(i)])
#define RUMBLE_SLOT(i) (&g_AtelRumbleSlots[RumbleSlotIndex(i)])
void Vibrate_SetStream(AtelRumbleChannel *r, AtelRumbleKey *p);
#endif /* FFX_Q2_H */

extern AtelOperation g_AtelOperationsEmpty[];


void Ch_WorkRestore(Chr *dst, Chr *src);
void AtelClearSepGroupMask(void);
void *AbmapGetBuildDateStr(void);
extern char g_AtelForceDisableHideFmt[];
extern s32 g_AtelPartyMask;

extern int g_AtelCtrlWorkIndex;
void AtelUpdatePadState();
void AtelUpdateWindowStatus(void);
void AtelRemoveActorBuffer(void);
void AtelClearBasicWorkCache(void);

SaTask *task_create_in_group(int group, SaTaskEntry entry, int arg, int priority);

extern MovieHeader *g_AtelMovieHeader;
typedef union { void *allocation; SaTaskGroup *group; } AtelMovieTasks;
typedef union { void *allocation; MovieWork *work; } AtelMovieBuffer;
extern AtelMovieTasks g_AtelMovieTaskBuffer;
extern AtelMovieBuffer g_AtelMovieBuffer;

extern SaGroupRef g_SaTaskGroups[8];

#endif
