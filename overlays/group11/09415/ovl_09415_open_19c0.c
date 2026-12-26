/* Effect 09415: water splashes of an event scene with Tidus and monsters 1 to 3. One timeline, started by effect flag
 * 0 of the event script, shows six splashes at fixed places, one of them named after Tidus, and makes bubbles around
 * a bone of each monster. Effect flag 1 ends the effect. No battle command uses it. */
#include "common.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern int g_motion_ready;
extern int g_effect_id;
extern int g_effect_frame;
extern void *g_ppp_packet_buf;
extern void *g_shape_packet_buf;
extern void *g_shape_packet_ptr;
extern struct HeapMgr g_particle_heap_mgr;
extern int g_tt_scene;
extern char g_msg_s1_time[];
extern char g_msg_effect_terminate[];

extern struct HeapMgr *g_PppCurrentHeapMgr;
extern float g_pppCameraMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern u8 *g_pppPacketPtr;

extern int timed_effect_ring_end_quiet(void *);

#define SHARED_FN sahagin_dive_effect_update
#define SHAPE_PACKET_PTR g_shape_packet_ptr
#define SHAPE_PACKET_BUF g_shape_packet_buf
#define MSG_FRAME g_msg_s1_time
#include "shared/func_01B019C0_09415.inc.c"
#undef SHARED_FN
#undef SHAPE_PACKET_PTR
#undef SHAPE_PACKET_BUF
#undef MSG_FRAME
