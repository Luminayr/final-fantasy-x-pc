#ifndef FFX_G4_H
#define FFX_G4_H

/* The player of particle shapes, the work of a Deci2 connection, and a few functions of snd, the SDK libraries,
 * particle, tk, platform, menu and op. */

#include "common.h"
#include "ffx/types.h"
#include "ffx/globals.h"
#include "ffx/funcs.h"

u8 *TOAdpShapeCursorId8Id9(void *p, int mode, int x, int y);

typedef struct ParticleShapePlayer {
    EE_PTR(DISC_WORD(ShapeAnimation)) anim;
    EE_PTR(ParticleFrameCursor) pos;
    u8 pad8[8];
    ShapeDrawWork shape;
} ParticleShapePlayer;

void KeLnsShpPlay_Step(ParticleShapePlayer *p);
void KeLnsShpPlay_Draw(ParticleShapePlayer *p);

/* ---- #88 c_29B560 ---- */
extern EE_PTR(struct Oef2Hdr) g_OpEtEncountOef2Hdr;      /* a member of g_OpusHandlePool */
void op_et_encount_effect_on(int a, int b);

extern s8 g_TkPadButtonBitTable[];
extern char g_TkPadIllegalControllerFmt[];
int TkFindPadButton(int a, int b, int c);
int TkGetControlerBindAnalogIndex(int a, int b, int c);

s32 *SndGetFootSepWork(s32 a, s32 b, s32 c);
s32 SndReportStandbyStatus(int wait);
void SndSetFootSep(s32 a, s32 b, s32 c, s32 d);

extern char g_FfxVideoModeFmt[] FFX_EE_ALIGN(8);
void FFXSetVideoMode(int a);

#define G4_DMAC_ENABLER (*(volatile u32 *)EE_ADDR(0x1000F520)) /* volatile: DMA D_ENABLER (HW MMIO) */
#define G4_DMAC_ENABLEW (*(volatile u32 *)EE_ADDR(0x1000F590)) /* volatile: DMA D_ENABLEW (HW MMIO) */
u32 sceDmaPause(volatile u32 *p);

double __floatdidf(s64 u);

extern u8 g_Deci2OpenWork[];
typedef struct Deci2OpenArgs { /* arguments of Deci2Call for sceDeci2Open */
    int protocol;
    int argument; /* third argument of the handler, see sceTtyHandler */
    int handler;
    int work;
} Deci2OpenArgs;
int sceDeci2Open(u16 a, int b, int c);

extern u8 g_SifRpcVersionString[4] FFX_EE_ALIGN(4);
extern void *g_SceLoadFileVersionString;
int _lf_version(void);

#endif
