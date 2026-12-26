#ifndef OVL_RESIDENT_H
#define OVL_RESIDENT_H

#include "common.h"
#include "battle_list.h"

/* Shared prototypes for the most frequently called resident ELF functions in overlays. */

struct AtelRumbleBank;
struct Chr;
struct Oef2Hdr;
struct PtrHolder8;
struct RcefMainCtx;
struct RcefObj;
struct SgDBuffDc;
struct Vec4;

/* VU0 / vector and matrix math */
extern void sceVu0ApplyMatrix(void *, void *, void *);
extern void sceVu0MulMatrix(void *, const void *, const void *);
extern void sceVu0OuterProduct(void *, const void *, const void *);
extern void sceVu0Normalize(void *, void *);
extern void sceVu0InversMatrix(void *, const void *);
extern void sceVu0AddVector(void *, void *, void *);
extern void sceVu0SubVector(void *, void *, void *);
extern void sceVu0ScaleVector(void *, void *, float);
extern void sceVu0CopyVector(void *, void *);
extern void sceVu0CopyMatrix(void *, void *);
extern void sceVu0UnitMatrix(void *);
extern void sceVu0RotMatrixZ(void *, void *, float);
extern void sceVu0RotMatrixX(void *, void *, float);
extern void sceVu0RotMatrixY(void *, void *, float);
extern void sceVu0ScaleVectorXYZ(void *, const void *, float);

/* Scalar math, trig, and libc */
extern float op_random(float);
extern float op_random_p(float);
extern double sqrt(double);
extern void *memset(void *, int, LIBC_SIZE(int));
extern int rand(void);

/* Battle, character, camera, and OEF runtime */
extern void Ch_Dispose(struct Chr *);
extern void Ch_ElemGetMatrix(struct Chr *, int, void *);
extern int Sg_GetCurExecFrames(void);
extern void Sg_SetFocus(int, int);
extern int AtelGetEffectFlag(int);
extern void TkSetVibrateStream(int, int, struct AtelRumbleBank *);
extern void MsCopyCameraMatrix(void *);
extern void MsCopyScreenMatrix(void *);
extern int MsRnd(void);
extern float frnd(void);
extern int MsGetBattleScene(void);
extern struct Chr *MsGetChrHandle(int);
extern int MsSetChrVisible(int, int);
extern int MsGetChrPos(int, float *);
extern int MsSetDamage(int, int, int);
extern int MsEffectSetMotion(int, int);
extern int op_oef2_sound_cue_multi(struct Oef2Hdr *, unsigned short, unsigned short, int);
extern int op_et_cue_busy_check(int);
extern void op_vram_clear(int, int);
extern void op_oef2_set2(void *);
extern void *op_oef2_a_get(struct Oef2Hdr *, int, int);
extern int op_oef2_tex_clut_cue_multi(struct Oef2Hdr *, unsigned short, unsigned short, int);
extern int sceGsSyncPath(int, int);

extern void MsEffectReady(int, int);
extern int MsEffectMotionLevel(int);
extern void MsEffectTerminate(int);
extern void op_oef2_set2(void *);
extern void *op_spr_alloc(int);
extern void op_spr_free(int);
extern int Sg_GetCurExecFrames(void);
extern void *Sg_PacketGetPtr(void);

/* Additional frequently referenced resident functions */
extern void sceVu0TransMatrix(void *, void *, void *);
extern int sceVu0ClipScreen(void *);
extern float TkDegtoRad(float);
extern void Ch_DrawMainSituation(int);
extern void ChN_ReadSystemMGRP(int, int);
extern void *Ch_GetRootGlobalMatrix(struct Chr *, void *);
extern void Ch_OptposGet(struct Chr *, int, void *);
extern void Ch_DrawSetSituation(struct Chr *, int);
extern void Ch_TextureLoadImage(struct Chr *, int);
extern void Sg_PLightDispose(void);
extern void Ch_PLightSetEnable(struct Chr *, int);
extern int Ch_EnClip(struct Chr *, int);
extern float Ch_GetFixHeight(struct Chr *);
extern void Sg_Blur(int);
extern struct SgDBuffDc *Sg_GetDBuffDC(int *);
extern void Sg_SetPause(signed char);
extern signed char Sg_GetPause(void);
extern void yiRenderEnable(int);
extern void yiRenderDisable(int);
extern int yiRectToOMD(void *, int, void *, int, void *, float *, float *, int);
extern void rcefMainFini(void *);
extern void rcefMainKickPar(struct RcefMainCtx *, struct RcefObj *, int, int);
extern void rcefGetChrElemPos(int, int, float *, float *);
extern void rcefGetChrPosOpt(int, int, float *);
extern void MsCameraSetScrDpt(int, float);
extern int MsGetChrBtlPos(int, float *);
extern int MsGetDamageInfo(int, int, int *, int *, int *);
extern int MsGetDamageStatus(int, int, unsigned int *, unsigned int *, unsigned int *, unsigned int *, unsigned int *, unsigned int *);
extern void MsDamageSetMotion(int, int, int);
extern int MsGetEff2Chr(int);
extern int MsEffectCheckMotion(int);
extern void MsEffectSetCameraBuf(unsigned int, int);
extern unsigned char *MsGetBattleList(int, int *);
extern unsigned char *MsGetTargetList(int, int *);
extern void KeThResHd_Init(void *, unsigned char, unsigned char);
extern int op_oef2_stream_cue(struct PtrHolder8 *, int, int);
extern int op_oef2_sound_cue_check(int);
extern int op_oef2_se_3d_on(struct PtrHolder8 *, const float *, int);
extern int op_et_weapon_afterimage(struct Chr *, int, int, int, int, int, int);
extern void op_et_weapon_afterimage_fade(int);
extern int op_mdc_size_get(struct Chr *, int, int);
extern void op_zbuf_fill(int);
extern void op_packet_add_ot_after_ppp(void *, int, int, int);
extern void op_wot_triger(int);
extern void func_002B37A0(void);
extern void op_oef2_set(void *, void *);
extern void op_spline_xyz_table(float *, float *, int);


extern void ChN_ReadSystemMGRPstart(int, int);
extern void Ch_BindToElem(struct Chr *, struct Chr *, int);
extern int Ch_DataRead(int);
extern void Ch_ClutDispose(void *);
extern void yiSetDrawMask(unsigned int);
extern unsigned int yiGetDrawMask(void);
extern void rcefSetTargets(int a, int b, int c, int d);
extern float rcefTargetGetDist(int);
extern float rcefTargetGetOriginAngle(void);
extern float rcefTargetGetHeight(int);
extern void rcefSetMove(int chr_id, int a1, int a2, int a3, int t0, int t1, float f12, float f13, float f14, float f15, float f16);
extern void rcefGetChrPosOptY0(int, int, float *);
extern float MsCameraGetScrDpt(void);
extern int MsGetDamageLimit(int, int);
extern void MsEffectPlayEndMotion(int);
extern signed char MsEffectGetTargetFlag(unsigned char);
extern void MsEffectCameraEnd(int);
extern void MsEffectSetCameraBufFloat(unsigned int, float);
extern void pppFpIDon(int);
extern void op_et_notice3_origin_off(void);
extern void op_oef2_tex_clut_ovl_trans(unsigned int);
extern void op_oef2_tex_clut_ovl_clear(unsigned int);
extern int DIntr(void);
extern int EIntr(void);

/* Resident functions that overlays call and no other shared header declares */
extern struct Chr *Ch_Allocate(int);
extern void Ch_ElemGetPos(struct Chr *, int, struct Vec4 *, struct Vec4 *);
extern int Ch_SetCalcNorm(struct Chr *, int);
extern void Ch_SetFieldMode(struct Chr *, int);
extern void Ch_SetGravMode(struct Chr *, int);
extern int Ch_SetHideEffect(struct Chr *, int);
extern void Ch_SetMotionType(struct Chr *, int);
extern void Ch_SetOrgMatrix(struct Chr *, float *);
extern void Ch_TextureLoadClut(struct Chr *, int);
extern int Ch_TextureSetClutBase(struct Chr *, int, int);
extern int Ch_TextureSetImageBase(struct Chr *, int, int);
extern void FlushCache(int);
extern void MsEffectEndMotion(int, int);
extern void MsCameraSetRoll(int, float);
extern float MsGetChrBtlDir(int);
extern float MsGetChrGround(int);
extern float MsGetChrWidth(int);
extern int MsGetColorStatus(int);
extern int MsGetMotionNum(int);
extern int MsGetSummonerNum(int);
extern void MsScreenOffset(float, float);
extern int MsSetChrVisibleAppear(int, int);
extern void Sg_PLightAllocate(int);
extern void Sg_PLightDefine(int, float, float, float, float, int, int, int, int);
extern int TkRestartSyncH(int);
extern double fabs(double);
extern int printf(const char *, ...); /* printf */
extern void op_mul_m(void *, const void *, const void *);
extern void op_num(const char *, ...);
extern int op_oef2_tex_clut_cue_check(int);
extern void op_oef2_tex_clut_cue_trans(int);
extern void op_spline_draw_path3(float *, float *, int, void *, unsigned char *);
extern void pppGetRotMatrixY(void *, unsigned int);
extern float Ch_GetScaleZ(struct Chr *);
extern int rcefGetChrElemNo(int, int);
extern void rcefSetVibrate(int, int);
extern void sceVu0RotMatrix(void *, void *, float *);
extern void yiSetBackColor(const int *);
extern void yiSetColorOffset(int *);
extern void yiSetColorScale(void *);
#endif /* OVL_RESIDENT_H */
