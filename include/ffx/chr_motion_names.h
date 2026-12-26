#ifndef FFX_G0_H
#define FFX_G0_H

/* The cache of motion names of the character viewer, picture capture, and paths of character files. */

#include "common.h"
#include "ffx/types.h"
#include "ffx/globals.h"
#include "ffx/funcs.h"

extern char g_ChrPathFmtDataTypeId[];
extern char g_ChrPathBuf[];
typedef struct {
    u16 id;
    u8 pad02[0x1E];
    char name[0x20];
} MotionNameRecord;

typedef struct {
    u8 header[0x10];
    MotionNameRecord records[0];
} MotionNameFile;

typedef struct {
    MotionNameFile *file;
    s32 occupied; /* Also set for a missing file to cache the failed lookup. */
    s32 count;
    s32 characterId;
} MotionNameCacheEntry;
extern MotionNameCacheEntry g_ChrMotionNameCache[50];

extern s32 g_SgCaptureDelay;
extern s32 g_SgCaptureId;
extern s32 g_SgCaptureContinuous;
extern s32 g_SgCaptureCounter;
extern u8 g_SgSjisCharClass[];
extern s8 g_SgCaptureTimestamp[];
extern u8 D_02004A1C __asm__(PORT_SYMBOL("0x2004A1C"));
extern u8 D_02004A20 __asm__(PORT_SYMBOL("0x2004A20"));
extern u8 D_02004A24 __asm__(PORT_SYMBOL("0x2004A24"));
extern u8 D_02004A28 __asm__(PORT_SYMBOL("0x2004A28"));
extern u8 D_02004A2C __asm__(PORT_SYMBOL("0x2004A2C"));
void Sg_Assert(int a, const char *b, const char *c, int d, char *buf, int f);

extern char g_AtelStrBattleEndMapReg[];

extern char g_AtelStrSetupChar2[];

struct AtelRumbleSlot;
struct AtelRumbleChannel;
int Vibrate_StepLevel(struct AtelRumbleSlot *e, struct AtelRumbleChannel *r, int duration);

extern sptr g_MovieMemWorkAlloc;
extern sptr g_MovieMemDataAlloc;
extern sptr g_MovieMemWork;

#endif
