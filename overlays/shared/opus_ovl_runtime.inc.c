/* Hands the Opus program of the scene to the resident interpreter and runs its particle parts (09466, 09651, 09652):
 * v6_runtime0.inc.c with the names of these overlays. The includer defines nothing. */
#define V6_RT0_VT50 g_opus_ovl_callbacks
#define V6_RT0_ERR_MEM g_msg_packet_mem_err
#define V6_RT0_ERR_SLOT g_msg_no_free_slot
#define V6_RT0_CFGS g_particle_cfgs
#define V6_RT0_SAVED_CFGS g_saved_particle_cfgs
#define V6_RT0_KEYS g_particle_slot_keys
#define V6_RT0_SLOTS g_particle_slots
#define V6_RT0_HEAP g_particle_heap_mgr

#define V6_RT0_FN_INIT opus_ovl_init
#define V6_RT0_FN_SHUTDOWN opus_ovl_shutdown
#define V6_RT0_FN_NOOP1 opus_ovl_callback08_stub
#define V6_RT0_FN_NOOP2 opus_ovl_callback3c_stub
#define V6_RT0_FN_NOOP3 opus_ovl_optional_callbacks_stub

#include "v6_runtime0.inc.c"
