#ifndef FFX_T2_H
#define FFX_T2_H

/* Pictures in the GS memory, TIM2 and RSD files, and functions of rc and yi. */

#include "common.h"
#include "ffx/types.h"
#include "ffx/id_map.h"
#include "ffx/globals.h"
#include "ffx/funcs.h"
#include "ffx/yi_map.h"
#include "ffx/rc_bg_ext.h"
#include "ffx/yi_scene_ext.h"
#include "ffx/field_particle.h"
#include "ffx/assert_funcs.h"
#include "ffx/gs_psm.h"

/* ---- yiImage resource manager (yiimage_17DC98.c, string "yiImage_loadTIM") ---- */
typedef struct YiImage {
    u32 flags;
    char name[0x104];
    u32 bp;                     /* 108: GS buffer pointer in 64-word units */
    u16 psm, tbw;
    u32 referenceCount;         /* 110: most referenced images upload first */
    u32 w114;
    s32 res;                    /* index into YiRenderWork.res */
    s32 x, y;
    u32 fadeIndex;              /* 124: index into YiRenderWork.ent or -1 */
    u8 pad128[4];
    u32 cbp;
    u16 clutPsm, clutFlag;
    u16 csa;
    u8 pad136[2];
    u16 clutIndex;
    u8 pad13A[2];
    u32 w, h;
    u8 *texData;
    void *clutData;
    u8 pad14C[4];
    u64 tex0, tex0Indexed;      /* 150: separate CLUT load for 4-bit textures */
    u64 regionRepeat, regionClamp;
    struct YiImage *next;
    u32 w174;
} YiImage;

int yiImageVramAlloc(YiTexturePage *r);
int yiImageTakeLastPage(YiTexturePage *r, YiImage *img);
int yiImageRman_serch(YiRenderWork *s, YiTexturePage *r, YiImage *img);
u32 yiImage_AllocVram(u32 size, int psm);
int yiIsPow2(int mask);
int yiPow2Ceil(int a);
int yiImageRectFree(YiTexturePage *r, YiImage *list, YiImage *img);
/* names of the pixel storage modes, terminated by a NULL name */
typedef struct YiPsmName { char *name; u32 psm; } YiPsmName;
extern YiPsmName g_YiPsmNameTable[];
extern char g_YiImageDumpModeFmt[] FFX_EE_ALIGN(8); /* "mode : '%s' BP:%04x\n" */
extern char g_YiImageDumpNameFmt[]; /* "    name : '%s'\n" */
extern char g_YiImageDumpRectFmt[] FFX_EE_ALIGN(8); /* "        (bx,by,w,h)(%03d,%03d,%03d,%03d)\n" */
extern char g_YiImageDumpClutFmt[] FFX_EE_ALIGN(8); /* "        (CLUT BP:0x%04X OFFSET:%02X)\n" */
extern char g_YiImageDumpTotalFmt[]; /* "..total %5.1f%% used.\n" */
extern char g_YiImageRmanEntryAssertName[];
extern char g_YiImageRmanColorModeMsg[] FFX_EE_ALIGN(8); /* "Invalid color mode" */
extern char g_YiImageGsMemOverflowFmt[]; /* "GSmem overflow.(%dx%d)\n'%s'" */
extern char g_YiImageGsMemOverflowMsg[] FFX_EE_ALIGN(8); /* "GSmem overflow." */

extern char g_YiFileReadErrorMsg[] FFX_EE_ALIGN(8); /* "Read Error\n" */
void sceVu0RotMatrixZ(void *dst, void *src, float a); /* rotations of a matrix, by axis */
void sceVu0RotMatrixX(void *dst, void *src, float a);
void sceVu0RotMatrixY(void *dst, void *src, float a);
int yiAnim_StartGroupAnim(void *p, int a, int b, int c);

/* 16-byte chunk header of the rcbg binary data ("YNED", "YNGM", ... tags in g_rcbgChunkTags) */
typedef struct YnChunk {
    char tag[4];
    int size;      /* payload size in 16-byte units */
    u16 h8;
    u16 index;     /* 0xA */
    u8 padC[4];
} YnChunk;
extern char *g_rcbgChunkTags[]; /* NULL-terminated chunk tag table */
extern char g_RcbgMainSrcFileName[]; /* "rcbgMain.c" */
extern char g_RcbgMainErrorFmt[]; /* "Error in %s, line %d: " */
extern char g_RcbgBinHeaderErrorMsg[] FFX_EE_ALIGN(8); /* "Bin Data: Header Error" */
int strncmp(const char *a, const char *b, LIBC_SIZE(unsigned) n); /* newlib strncmp (as called by _findenv_r) */
int rcbgChkId(char *tag);
void rcdtParseSet(RcdtParse *cs, RcdtChunk *p);
RcdtChunk *rcdtChunkNew(void);
RcdtParse *rcdtParseNew(void);
void rcdtParseSetMode(RcdtParse *r, int mode);
int rcdtParseGetMode(RcdtParse *r);
void rcbgPreInit(void);
void rcbgPreLoad(RcdtParse *r);
void rcbgSceneLoad(RcbgScene *p, RcdtParse *r);
void rcbgSceneModelLoad(RcbgScene *owner, RcdtParse *r);
void rcbgSceneTrxLoad(RcbgScene *owner, RcdtParse *r);
RcbgTrxTex *rcbgFpTrxTexNew(void);
void rcbgPreAddObject(void *o);
void rcbgTrxLoad(RcbgTrx *o, RcdtParse *r);
void rcbgTrxTexLoad(RcbgTrxTex *o, RcdtParse *r);
RcbgObject *rcbgSceneGetObject(RcbgScene *p, int id, int n);
void rcbgSceneDelObject(RcbgScene *p, RcbgObject *o);
void rcbgSceneDelObjects(RcbgScene *p, int id);
void rcbgSceneProc(RcbgScene *p);
void rcbgSceneProcLayer(RcbgScene *p);
void rcbgSceneDrawLayer(RcbgScene *p);
void rcbgSceneDrawLayerAfterOt3d(void *pool, void *unused);
void rcbgSceneDrawLayerSorted(RcbgScene *scene, int lateOnly, int farOnly);
void rcbgSceneSetChadist(RcbgScene *p);
void rcbgSceneShakeUpdate(RcbgScene *p);
void rcbgSceneRollUpdate(RcbgScene *p);
void rcbgLayerProc(RcbgLayer *v);
extern char g_RcbgSceneSrcFileName[];
void *_rcCalloc(int n, int size, const char *file, int line); /* allocator taking the caller's file/line */
void *rcbgGuideNew(void);
void rcbgDebugInitStub(void);
void rcbgDebugFiniStub(void);
void rcbgDebugDraw(void);
void rcbgPreFini(void);
void rcbgPreProc(void);
void rcbgPreDraw(void);
void rcbgPreDrawLayerChadist(void);
void rcbgGuideDelete(void *p);
void Yn_BattleCaptureNum(void);
void rcbgPreAddFpObjects(void);
extern float g_RcbgScreenWorldMatrix[16];
extern float g_RcbgClipWorldMatrix[16];
/* polygon record of an RSD model (0x60 bytes) */
typedef struct RsdPrim {
    u32 flags;     /* bit0: set from the first value of the record */
    u32 vtx[4];    /* vertex indices */
    u32 nrm[4];    /* normal indices */
    int tex;       /* 0x24: texture index, -1: none */
    u8 pad28[8];
    struct RsdUV { int u, v; } uv[4]; /* 0x30 */
    u8 col[4][4];  /* 0x50: RGBA per vertex */
} RsdPrim;

typedef struct RsdUV RsdUV;
/* RSD model description loaded by rcdtRsdLoad (string "rcdtRsd2.c") */
typedef struct RsdData {
    int nvtx;
    Vec4 *vtx;
    int nnrm;
    Vec4 *nrm;
    int nprim;
    RsdPrim *prim;
    int count;     /* 0x18: entries of names */
    char **names;  /* 0x1C */
} RsdData;
/* Six RSD keywords and the null pointer that ends the token search. */
extern u8 *const g_RcdtRsdKeys[7];
extern char g_RcdtErrorFmt[]; /* "Error in %s, line %d: " */
extern char g_RcdtRsdNotFoundMsg[] FFX_EE_ALIGN(8);
extern char g_RcdtRsdSeparators[] FFX_EE_ALIGN(8); /* "[]=" */
extern char g_RcdtRsdLoadPlyNotFoundMsg[] FFX_EE_ALIGN(8);
extern char g_RcdtExtMat[]; /* "mat" */
extern char g_RcdtExtMa2[] FFX_EE_ALIGN(8); /* "ma2" */
extern char g_RcdtRsdLoadMatRsdNotFoundMsg[];
extern char g_RcdtRsdAssertFmt[]; /* "Assertion failed : %s, file:%s, line:%d" */
extern char g_RcdtRsdAssertPolygonCount[] FFX_EE_ALIGN(8); /* "cnt == self->m_cntPolygon" */
extern char g_RcdtRsdLoadMatRsd2NotFoundMsg[] FFX_EE_ALIGN(8);
extern char g_RcdtTm2SrcName[] FFX_EE_ALIGN(8);
int strcasecmp(const char *a, const char *b); /* newlib strcasecmp (tolower compare) */
void rcdtRsdLoad_LoadMatRsd(RsdData *d, char *file);
void rcdtRsdLoad_LoadMatRsd2(RsdData *d, char *file);
int rcdtChunkLoadFromFile(RcdtChunk *p, char *file);
char *strrchr(char *s, int c); /* newlib strrchr */
void yiStrToLower(char *s);
void rcdtRsdLoad_LoadPly(RsdData *d, char *file);
void rcdtRsdLoad_LoadMat(RsdData *d, char *file);
/* TIM2 picture header (strings "rcdtTm2.c", "Image Type Error") */
typedef struct Tim2Pic {
    u32 totalSize;
    u32 clutSize;
    u32 imageSize;
    u16 headerSize;
    u16 clutColors;
    u8 picFormat;
    u8 mipMaps;
    u8 clutType;
    u8 imageType;   /* 4: 4 bit, 5: 8 bit */
    u16 width;
    u16 height;
    union {
        u64 value;
        struct { u16 low, middle; u32 high; } parts;
    } gsTex0;
    u64 gsTex1;
    union {
        u32 value;
        /* A place in GS memory instead, in units of 16 pixels as in Oef2Texture; valid if the last
           reserved byte of the file header is not 0 */
        struct { u8 bufferWidth, pad, x, y; } place;
    } gsRegs;
    u32 gsTexClut;
} Tim2Pic;
typedef struct Tim2FileHeader {
    u32 magic;
    u8 version, format;
    u16 pictureCount;
    u8 reserved[8];
} Tim2FileHeader;

int rcdtTm2GetPsm(Tim2Pic *pic);

typedef struct Tim2Img {
    Tim2FileHeader fileHdr;
    Tim2Pic pic;
    void *image;   /* 0x40 */
    void *clut;    /* 0x44 */
    int texType;   /* 0x48: from rcdtTm2GetPsm */
    u8 pad4C[4];
} Tim2Img;

void rcdtTm2Init(Tim2Img *image);
void rcdtTm2Fini(Tim2Img *image);
extern char g_RcdtTm2ErrorFmt[] FFX_EE_ALIGN(8); /* "Error in %s, line %d: " */
extern char g_RcdtTm2NotFoundMsg[]; /* "File not found" */
extern char g_RcdtTm2ImageTypeErrorMsg[]; /* "Image Type Error" */
void rcdtTm2ClutAlphaToPs2(void *clut);
int rcdtTm2LoadEx(Tim2Img *o, char *file, int swizzle);
void rcdtTm2CopyRect(Tim2Img *t, u8 *dst, int x, int y, int w, int h);
typedef struct Tim2Clut16 { u32 c[16]; } Tim2Clut16; /* a 16 colour CLUT */
/* polygon written into the model by rcbgGuideMakeModelFromId */
typedef struct GuidePoly { u8 col[3][4]; u16 v[3]; u16 h12; } GuidePoly;
extern char g_RcbgGuideSrcFileName[];
extern char g_RcbgGuideTooManyPolygonsFmt[]; /* "Guide Map Error:ID MAP no POLYGON oosugi desu!! [%d MAX:%d]" */
void rcbgModelCreateOnePrimH(S2Vt *m, int type, int n, int nvtx, int normals);
void rcbgRestoreReg(void);
void rcMat4fSetTranslate(float *matrix, float x, float y, float z);
void rcMat4fSetTranslateVec3f(void *out, float *v);
void rcBBoxSet(RcBBox *box, Vec4 *v, int n);
float rcBBoxGetShortConvertScale(RcBBox *box);
void rcbgModelFToS0(void *dst, Vec4 *v, int n, float f);
void rcbgGuideSetModelSub(struct RcbgGuide *g);
void rcbgGuideMakeModelFromId(struct RcbgGuide *g);

extern u8 g_BtlCommandActor;
int AtelGetMyBufferSize(ScrBlobQ *bin);
void AtelBattleSetUp(ScrBlobQ **bins, s32 *scriptFlags, int count, void *vars, void *localWork, void *actorWork, int ctrl_id, AtelCtrlHook onEvent);
void MsBattleError(char *name);
void MsAtelUpdate0(EvGameState *ctrl);
void MsAtelUpdate1(EvGameState *ctrl);
void MsAtelUpdate2(EvGameState *ctrl);
extern u8 g_MsAtelBattleWorkBuf[] FFX_EE_ALIGN(8);
extern u8 g_MsAtelActorWorkBuf[] FFX_EE_ALIGN(8);
extern char g_MsAtelActorWorkMemLabel[]; /* "act_work" */
extern char g_MsAtelLocalWorkMemLabel[]; /* "act_local" */
extern char g_MsAtelCamWorkErrMsg[]; /* "cam" */

#include "ffx/yi_scene_ext.h"
#include "ffx/field_particle.h"
extern char g_YiFpBindPosDebugFmt[] FFX_EE_ALIGN(8); /* "**** mpfpbindpos id:%d pos:%f,%f,%f\n" */
void AtelBindFp(Actor *a, int b, int c);
void AtelBindFpPos(Actor *a, int id, float x, float y, float z);
void AtelBindFpOff(Actor *a, int v);
void Atel_JumpToEntrance(int v);
void yiGetBackColor(int *v);
void yiGetFogParam(float *x, float *y, float *z);
void yiGetFogColor(int *v);
void yiSetFogParam(float x, float y, float z);
void yiSetFogColor(int *v);
int yiCheckDObj(u32 v);
void yiSetRenderParam(int v);
void yiSetPaletteHsv(float a, float b, float c, float d);
void yiSetPaletteMulAdd(float a, float b, float c, float d, float e, float f);
void Native_MapSpriteWaitEnd(Actor *a, AtelOpState *op, ScriptCtx *ctx);
void Yn_SetChadistEnable(int v);
int Yn_MapPartAnimeGetCount(int idx);
void Yn_PreBgSetScrOffset(float a, float b);
float Yn_PreBgGetScrOffsetX(void);
float Yn_PreBgGetScrOffsetY(void);
void Yn_SceneShakeStart(int idx, float f, int a, int b, int c);
void Yn_SceneShakeStop(void);
void Yn_PreBgSetScrBank(float f);
float Yn_PreBgGetScrBank(void);
void Yn_SceneRollStart(int idx, float a, int b, float c);
void Yn_SceneRollStop(void);
void YnMapChain_clearBit0(void);
void Yn_MapPartScaleTo(int idx, float a, float b, int c);
void Yn_MapPartMoveTo(int idx, float a, float b, int c);
void Yn_GuideMapSetMapNo(int v);
void pppFpDispDebug_thunk(void);
void pppFpIDfree(u16 id);
void pppFpIDonAll(void);
void pppFpFreeAll(void);
void pppFpGrpForceOff(u16 id);
/* debug dumps (rcPrint, a stub in place of printf) */
typedef struct RsdPoly { s32 type; s32 v[4]; u8 pad14[0x10]; s32 w24; u8 pad28[0x38]; } RsdPoly; /* 0x60 bytes */
typedef struct Rsd { s32 nvert; float (*vert)[4]; s32 nnorm; float (*norm)[4]; s32 npoly; RsdPoly *poly; } Rsd;
typedef struct OmdPrimSize { u8 size[8]; } OmdPrimSize;   /* byte stride for each primitive type */
typedef struct OmdPrimName { char *name[8]; } OmdPrimName; /* "OMD_G3", "OMD_G3L", ... */
extern OmdPrimSize g_RcbgOmdPrimSizes;
extern OmdPrimName g_RcbgOmdPrimTypeNames;
extern char g_RcDumpTex0TextureFmt[], g_RcDumpTex0ClutFmt[], g_RcdtRsdDumpBeginMsg[], g_RcdtRsdDumpVertexCountFmt[], g_RcdtRsdDumpVectorFmt[], g_RcdtRsdDumpNormalCountFmt[], g_RcdtRsdDumpPolygonCountFmt[], g_RcdtRsdDumpPolygonFmt[], g_RcdtRsdDumpEndMsg[];
extern char g_RcbgOmdDumpHeaderMsg[], g_RcbgOmdDumpFlagFmt[], g_RcbgOmdDumpAddrsFmt[], g_RcbgOmdDumpCountsFmt[], g_RcbgOmdDumpAlphaFmt[], g_RcbgOmdDumpReservedFmt[], g_RcbgOmdDumpVnaFmt[], g_RcbgOmdDumpPrimHeaderMsg[];
extern char g_RcbgOmdDumpPrimTypeFmt[], g_RcbgOmdDumpPrimCountFmt[], g_RcbgOmdDumpPrimTexFmt[], g_RcbgOmdDumpPrimTex0Fmt[], g_RcbgOmdDumpEndMsg[], g_RcFopenModeWriteText[];
extern FfxGameFile *g_RcBBoxDumpFile;
FfxGameFile *fopen(const char *file, const char *mode);
int fclose(FfxGameFile *fp);
/* GIF packet helpers (R2Pkt = DMA packet being built) */
void rcPacketDataInit(R2Pkt *pkt);
void rcPacketDataOpenAdr(R2Pkt *pkt, void *buf);
int rcPacketDataCloseAdr(R2Pkt *pkt);
void rcPacketDataDraw(R2Pkt *pkt);
int rcLog2(int n);
R2Qw *rcbgRestoreRegPacket(R2Qw *p);
void rcbgPalInit(RcPaletteAnimation *p);
void rcbgPalFini(RcPaletteAnimation *p);
void *Sg_MemGetTmp(s32 size);
extern char g_RcbgMapIdPathFmt[] FFX_EE_ALIGN(8);
void rcbgLayerInit(RcbgLayer *v);
/* frame-animation block at RcbgLayer+0x90 (0x20 bytes, cleared by rcbgAnimeInit) */
void rcbgAnimeSetDataCnt(R2Anim *a, int n);
void rcbgAnimeInit(R2Anim *a);
void rcbgLayerAnimeFini(R2Anim *a);
extern char g_RcbgAnimeSrcFileName[];
RcbgTrx *rcbgTrxNew(void);
void rcbgLayerLoad(RcbgLayer *v, RcdtParse *r);
void rcbgLayerLoadCalcCenter(RcbgLayer *v);
void rcbgModelLoad(S2Vt *o, RcdtParse *r);
extern char g_RcbgLoadSrcFileName[];

float sqrtf(float x);
int MsVectorGetSide(float nx, float nz, float dx, float dz);

typedef struct R2MoveOut {
    u8 pad_00[0x30];
    float pos[3];
    u8 pad_3C[0x30];
    float dy;
} R2MoveOut;
void MsCameraFocusWeights(MsCameraTrack *rec, MsCameraArea *area);

#endif
