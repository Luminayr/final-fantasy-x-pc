/* Effect 09577 (Summon, Summon Anima): task that drives the scene; code in overlays/update_ribbon_battle_scene.inc.c,
 * shared with 09196. A prop model falls from above and rises again, two copies of a second model appear, then the
 * caster becomes visible, moves and gets the first model on one of its bones. It also steers the camera task in
 * ovl_09577_01b06218.c. If MsGetAnimaChainOff is set, the second motion of the copies and its particles are skipped. */
#define SYM_closeA "EgoSumVec_detach_thunk"
#define SYM_closeB "EgoRtPos_detach_thunk"
#define SYM_closeDraw "EgoOmd_detach_thunk"
#define SYM_closeFirst "EgoChr_detach_thunk"
#define SYM_closeNode "EgoVec_detach_thunk"
#define SYM_closePass "EgoDttTail_detach"
#define SYM_closeRibbon "EgoVecStk_detach"
#define SYM_closeSecond "EgoChr_restore_thunk"
#define SYM_driftLink "EgoAddVec_init"
#define SYM_initEffect "EgoSe_init"
#define SYM_linkB "EgoRtPos_init"
#define SYM_makeEmitter "EgoNdPart_init"
#define SYM_modeEffect "EgoSe_start_thunk"
#define SYM_openDraw "EgoOmd_init"
#define SYM_spinLink "EgoAddIVec_init"
#define SYM_startChild "EgoChr_set_hide_thunk"
#define SYM_unlinkDrift "EgoAddVec_detach_thunk"
#define SYM_unlinkSpin "EgoAddIVec_detach_thunk"
#define SYM_unlinkTransform "EgoStdMat_detach_thunk"
#include "../../update_ribbon_battle_scene.inc.c"
