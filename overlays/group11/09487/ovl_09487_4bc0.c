#include "common.h"

#include "ovl_resident.h"
#include "p8_api.h"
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

#include "shared/reaper_main_update.inc.c"
