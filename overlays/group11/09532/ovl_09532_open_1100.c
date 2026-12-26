#include "common.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern int g_effect_id;
extern int g_effect_frame;
extern void *g_ppp_packet_buf;
extern void *g_anim_particle_packet_buf;
extern void *g_anim_particle_packet_ptr;
extern struct HeapMgr g_particle_heap_mgr;
extern int g_tt_scene;
extern char g_msg_frame[];
extern char g_msg_effect_terminate[];

extern struct HeapMgr *g_PppCurrentHeapMgr;
extern float g_pppCameraMatrix[4][4];
extern float g_pppScreenMatrix[4][4];
extern u8 *g_pppPacketPtr;

extern int timed_effect_ring_end_quiet(void *);

#define SHARED_FN timed_effect_ready_poll
#define SHARED_S1 g_cue_done
#define SHARED_S2 g_ready_sent
#define SHARED_S3 g_effect_id
#define SHARED_S4 g_motion_ready
#include "shared/func_01B01A08_09089.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4

#define SHARED_FN luca_water_lines_update
#define SHAPE_PACKET_PTR g_anim_particle_packet_ptr
#define SHAPE_PACKET_BUF g_anim_particle_packet_buf
#define MSG_FRAME g_msg_frame
#include "shared/func_01B019C0_09415.inc.c"
#undef SHARED_FN
#undef SHAPE_PACKET_PTR
#undef SHAPE_PACKET_BUF
#undef MSG_FRAME
