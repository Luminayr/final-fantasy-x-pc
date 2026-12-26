/* Effect 09750 (Judgment Day): the names of this overlay for the particle runtime. */
#define V6_RT0_VT50 g_overlay_header
#define V6_RT0_ERR_MEM g_packet_overflow_text
#define V6_RT0_ERR_SLOT g_no_free_slot_text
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

#include "../../v6_runtime0.inc.c"
