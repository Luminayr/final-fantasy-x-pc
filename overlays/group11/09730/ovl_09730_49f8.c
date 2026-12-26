#include "common.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern u8 *g_ppp_packet_buf;
extern int g_effect_id;
extern struct PtrHolder8 *g_reaper_sound_cue;
extern struct HeapMgr g_particle_heap_mgr;
extern int g_effect_frame;
extern float g_reaper_anchor_pos[4];
extern int g_tt_scene;

extern struct HeapMgr *g_PppCurrentHeapMgr;
extern float g_pppCameraMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern int g_pppUpdatePaused;
extern u8 *g_pppPacketPtr;

#define SHARED_FN timed_effect_ready_poll_motion
#define SHARED_S1 g_cue_done
#define SHARED_S2 g_ready_sent
#define SHARED_S3 g_effect_id
#define SHARED_S4 g_motion_ready
#include "shared/func_01B02AD0_09142.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4

#include "shared/reaper_main_update.inc.c"
