/* Effect 09613 (Summon): has no scene code of its own in C. The scene is an Opus program in the embedded OEF2
 * archive; this file hands it to the resident Opus interpreter, runs it in three phases per frame and manages up to
 * 64 particle parts for it. The image is byte for byte the same as 09192, which no battle command uses. */
#define V6_RT0_VT50 g_opus_ovl_callbacks
#define V6_RT0_PR_OPS g_particle_prop_ops
#define V6_RT0_ERR_MEM g_msg_packet_mem_err
#define V6_RT0_ERR_SLOT g_msg_no_free_slot
#define V6_RT0_CFGS g_particle_cfgs
#define V6_RT0_SAVED_CFGS g_saved_particle_cfgs
#define V6_RT0_KEYS g_particle_slot_keys
#define V6_RT0_SLOTS g_particle_slots
#define V6_RT0_HEAP g_particle_heap_mgr
#define V6_RT0_OEF2_HDR g_effect_oef2_data
#define V6_RT0_OEF2_END g_opus_pool_mem

#define V6_RT0_FN_INIT opus_ovl_init
#define V6_RT0_FN_NOOP1 opus_ovl_callback08_stub
#define V6_RT0_FN_NOOP2 opus_ovl_callback3c_stub
#define V6_RT0_FN_NOOP3 opus_ovl_optional_callbacks_stub
#define V6_RT0_FN_BOOT opus_ovl_boot
#define V6_RT0_FN_INIT_SLOT opus_ovl_part_init_slot

#include "../../v6_runtime0.inc.c"
