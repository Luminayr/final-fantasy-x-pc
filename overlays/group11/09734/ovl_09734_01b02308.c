/* Effect 09734 (Candle of Life): one frame of the timed effects of the scene. */
#include "common.h"
#include "timed_effect.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern int g_motion_ready;
extern int g_pppUpdatePaused;
extern struct HeapMgr *g_PppCurrentHeapMgr;
extern struct HeapMgr g_particle_heap_mgr;
extern float g_pppScreenMatrix[4][4];
extern float g_pppCameraMatrix[4][4];
extern u8 *g_ppp_packet_buf;
extern u8 *g_pppPacketPtr;
extern TtRing g_tt_scene;
extern int g_effect_id;
extern int g_effect_frame;

#define SHARED_FN timed_effect_pause_ring_update
#define SHARED_S1 &g_particle_heap_mgr
#define SHARED_S2 timed_effect_ring_update
#define SHARED_S3 &g_tt_scene
#define SHARED_S4 g_effect_frame
#include "shared/func_01B023C8_09232.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4
