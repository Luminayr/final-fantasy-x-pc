#ifndef FFX_V0_H
#define FFX_V0_H

/* GS packets that load a texture of a character, and functions of atel, chr, tk, main and menu. */

#include "ffx/int64.h"
#include "ffx/gs_regs.h"

void Ch_RomReadEventMGRPcb(CdReadRequest *req);

/* GS register images (field layout of the Sony libgraph sceGs* types) */
typedef struct V0GifTag {
    u64 NLOOP : 15;
    u64 EOP : 1;
    u64 pad16 : 16;
    u64 id : 14;
    u64 PRE : 1;
    u64 PRIM : 11;
    u64 FLG : 2;
    u64 NREG : 4;
    u64 REGS0 : 4;
    u64 REGS1 : 4;
    u64 REGS2 : 4;
    u64 REGS3 : 4;
    u64 REGS4 : 4;
    u64 REGS5 : 4;
    u64 REGS6 : 4;
    u64 REGS7 : 4;
    u64 REGS8 : 4;
    u64 REGS9 : 4;
    u64 REGS10 : 4;
    u64 REGS11 : 4;
    u64 REGS12 : 4;
    u64 REGS13 : 4;
    u64 REGS14 : 4;
    u64 REGS15 : 4;
} V0GifTag;

typedef struct V0GsBitbltbuf {
    u64 SBP : 14;
    u64 pad14 : 2;
    u64 SBW : 6;
    u64 pad22 : 2;
    u64 SPSM : 6;
    u64 pad30 : 2;
    u64 DBP : 14;
    u64 pad46 : 2;
    u64 DBW : 6;
    u64 pad54 : 2;
    u64 DPSM : 6;
    u64 pad62 : 2;
} V0GsBitbltbuf;

typedef struct V0GsTrxpos {
    u64 SSAX : 11;
    u64 pad11 : 5;
    u64 SSAY : 11;
    u64 pad27 : 5;
    u64 DSAX : 11;
    u64 pad43 : 5;
    u64 DSAY : 11;
    u64 DIR : 2;
    u64 pad61 : 3;
} V0GsTrxpos;

typedef struct V0GsTrxreg {
    u64 RRW : 12;
    u64 pad12 : 20;
    u64 RRH : 12;
    u64 pad44 : 20;
} V0GsTrxreg;

typedef struct V0GsTrxdir {
    u64 XDIR : 2;
    u64 pad2 : 62;
} V0GsTrxdir;

/* DMA tag + VIF DIRECT + GIF A+D list that sets up a host->local image transfer (0x60 bytes) */
typedef struct V0GsLoadPk {
    /* 0x00 */ u32 dma[2];
    /* 0x08 */ u32 vif0;
    /* 0x0C */ u32 vif1;
    /* 0x10 */ V0GifTag giftag;
    /* 0x20 */ V0GsBitbltbuf bitbltbuf;
    /* 0x28 */ s64 bitbltbufaddr;
    /* 0x30 */ V0GsTrxpos trxpos;
    /* 0x38 */ s64 trxposaddr;
    /* 0x40 */ V0GsTrxreg trxreg;
    /* 0x48 */ s64 trxregaddr;
    /* 0x50 */ V0GsTrxdir trxdir;
    /* 0x58 */ s64 trxdiraddr;
} V0GsLoadPk;

typedef struct ChrTextureUpload {
    /* 0x00 */ V0GsLoadPk pk;
    /* 0x60 */ u32 data;
    /* 0x64 */ u16 tbw;
    /* 0x66 */ u16 blocks;
    /* 0x68 */ s16 fixedBase;
    /* 0x6A */ u16 tbp;
    /* 0x6C */ int clutBlocks; /* set by Ch_TextureSetClut only */
} ChrTextureUpload;

s32 Sg_GsloadSetBase(ChrTextureUpload *t);
void Sg_GsloadInitPacket(V0GsLoadPk *p, int dbw, int dpsm, int dsax, int dsay, int rrw, int rrh);
void Ch_TextureSetImage(ChrTextureImage *h, ChrTextureUpload *t);
void Ch_TextureSetClut(ChrPaletteSource *in, ChrTextureUpload *t);

/* GS register numbers and value builders (Sony libgraph names/layout) for the writers in sg_11D750.c */
#define SCE_GS_PSMZ24     0x31
#define SCE_GS_SET_RGBAQ(r, g, b, a, q) \
    ((u64)(r) | ((u64)(g) << 8) | ((u64)(b) << 16) | ((u64)(a) << 24) | ((u64)(q) << 32))
void Sg_GsRGBAQZ(int r, int g, int b, int a, int q);
void Sg_GsZBUF(int zmsk);
void Sg_GsZBUF2(int zmsk);

/* Clear a command with one quadword store before the cursor is read again. */
static inline void sgClearQword(u_long128 *slot)
{
    *slot = 0;
}

extern s32 g_SgGsPacketStartIdx;    /* index of the open GIF tag in g_SgGsPacket */
extern GsDmaPkt *g_SgGsPacketHead; /* the open GIF tag (NLOOP patched when the list is closed) */

s32 Native_0110_MsgGetInputValue(Actor *a, AtelOpState *op, ScriptCtx *ctx);

s32 sg_getdbtype(int kind);

extern char g_CacheExist2AssertName[], g_CacheFileMissingFmt[]; /* message strings of Cache_Exist2 */

void Atel_SetLevelVectors(Actor *a, float x, float y, float z);

void Atel_SetSpritePos(int i, int a, int b);
void Atel_SetSpriteScale(s32 a, float x, float y);
void TOSetMacroCommandBaseType(int id, int index, int type);
void TOSetMacroCommandNumber(int id, int index, MenuMacroValue value);
void AtelSetEncountBattleEndStatus(AtelBattleEndStatus a, s32 b, s32 c);

void AtelSetCurMoveDuration(Actor *a, float v);
void AtelSetCurMoveProgress(Actor *a, float v);

void AtelSetPos3d(Actor *a, int flag, float x, float y, float z);

void Atel_CalcSpline(float *out, ScriptSpline *path, float f);
void Atel_CalcSpline3(float *out, ScriptSpline *path, float f);

int Math_InRadius(float w, float x, float y, float z);
float Math_WrapAngle(float a);
float Math_MinAbs(float a, float b);
void Atel_SetSpriteColor(int i, int r, int g, int b);

void Math_PolarToVector(float *out, float a, float b, float c);

float sqrtf(float x); /* libm, linked at 0x2E9708 */
void Script_GetWorkerPos(int id, float *px, float *py, float *pz);

int Math_FacingWithin(float a, float b, float c, float d, float e, float f);

#endif
