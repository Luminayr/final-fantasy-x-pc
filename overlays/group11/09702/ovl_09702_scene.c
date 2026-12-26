/* Effect 09702: plays one particle effect at a fixed place in the scene. The debug texts of the original call it
 * "genko". Atel effect flag 0 runs it and flag 1 ends it. No battle command uses this effect. */
#include "ffx/oef2.h"
#include "timed_effect.h"
#include "looping_particle.h"

#include "ovl_resident.h"
#include "p8_api.h"
extern int g_cue_done;
extern int g_ready_sent;
extern int g_motion_ready;
extern u8 *g_particle_heap_buf;
extern u8 *g_ppp_packet_buf;
extern int g_effect_id;
extern Oef2Hdr *g_effect_oef2;
extern char g_msg_s1_genko_init[];
extern int g_effect_frame;
extern TtRing g_tt_scene;
extern TtEnt g_effect_timeline[];
extern PppPropOps g_particle_prop_ops[];
extern struct Oef2Hdr g_effect_oef2_data;
extern u8 g_work_mem[];
extern char g_msg_s1_genko_close[];
extern char g_msg_op_effect_init[];
extern char g_msg_effect_terminate_time[];

extern u8 *g_pppPacketPtr;

int sin_pyrefly_init(Slot80 *part)
{
    effect_debug_log(g_msg_s1_genko_init, g_effect_frame);
    StartParticlePart(part, &g_particle_heap_mgr, g_particle_cfg, 0);
    SetPartPosition(part, 0.0f, -2.0f, -30.59998893737793f);
    SetPartAngles(part, 0, 0, 0);
    SetPartScale(part, 0.208064004778862f);
    return 1;
}

int sin_pyrefly_update(Slot80 *part)
{
    return RunPart(part);
}

int sin_pyrefly_close(Slot80 *part)
{
    effect_debug_log(g_msg_s1_genko_close, g_effect_frame);
    return FreePart(part);
}

#define SHARED_FN timed_effect_single_ring_init
#define SHARED_S1 effect_debug_log
#define SHARED_S2 g_msg_op_effect_init
#define SHARED_S3 g_work_mem
#define SHARED_S4 g_particle_heap_buf
#define SHARED_S5 g_ppp_packet_buf
#define SHARED_S6 g_effect_id
#define SHARED_S7 g_effect_oef2
#define SHARED_S8 &g_effect_oef2_data
#define SHARED_S9 g_particle_cfg
#define SHARED_S10 g_particle_heap_mgr
#define SHARED_S11 timed_effect_ring_init
#define SHARED_S12 g_tt_scene
#define SHARED_S13 g_effect_timeline
#include "shared/func_01B007B0_09337.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4
#undef SHARED_S5
#undef SHARED_S6
#undef SHARED_S7
#undef SHARED_S8
#undef SHARED_S9
#undef SHARED_S10
#undef SHARED_S11
#undef SHARED_S12
#undef SHARED_S13

int effect_release_stub(void)
{
    return 1;
}

int effect_callback08_stub(void)
{
    return 1;
}

#define SHARED_FN timed_effect_ready_poll
#define SHARED_S1 g_cue_done
#define SHARED_S2 g_ready_sent
#define SHARED_S3 g_effect_id
#define SHARED_S4 g_motion_ready
#include "shared/func_01B010A0_09299.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4

#define SHARED_FN sins0300_pyreflies_update
#define SHARED_S1 g_motion_ready
#define SHARED_S2 g_particle_heap_mgr
#define SHARED_S3 g_ppp_packet_buf
#define SHARED_S4 timed_effect_ring_update
#define SHARED_S5 g_tt_scene
#define SHARED_S6 timed_effect_ring_end
#define SHARED_S7 effect_debug_log
#define SHARED_S8 g_msg_effect_terminate_time
#define SHARED_S9 g_effect_frame
#define SHARED_S10 g_effect_id
#include "shared/func_01B01158_09299.inc.c"
#undef SHARED_FN
#undef SHARED_S1
#undef SHARED_S2
#undef SHARED_S3
#undef SHARED_S4
#undef SHARED_S5
#undef SHARED_S6
#undef SHARED_S7
#undef SHARED_S8
#undef SHARED_S9
#undef SHARED_S10

int effect_callback3c_stub(void)
{
    return 1;
}

int effect_optional_callbacks_stub(void)
{
    return 1;
}

void mtx_normalize_3x3(float *matrix)
{
    sceVu0Normalize(matrix, matrix);
    sceVu0Normalize(matrix + 4, matrix + 4);
    sceVu0Normalize(matrix + 8, matrix + 8);
}

void chr_get_elem_mtx_normalized(struct Chr *chr, int bone, float *matrix)
{
    Ch_ElemGetMatrix(chr, bone, matrix);
    mtx_normalize_3x3(matrix);
}
