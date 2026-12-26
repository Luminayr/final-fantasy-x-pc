/* Effect 09754: no battle command uses it. The scene is no C code but an Opus program in the embedded OEF2 archive,
 * with 13 textures, one particle file and no sound. The boot function here hands the program to the Opus interpreter
 * of the main program; the other functions run it each frame and manage up to 64 particle parts for it. The init in
 * ovl_09754_0848.c differs from the usual one: it does not clear video memory first. */
#define V6_RT0_PR_OPS g_particle_prop_ops
#define V6_RT0_ERR_MEM g_packet_overflow_text
#define V6_RT0_ERR_SLOT g_no_free_slot_text
#define V6_RT0_CFGS g_particle_cfgs
#define V6_RT0_SAVED_CFGS g_saved_particle_cfgs
#define V6_RT0_KEYS g_particle_slot_keys
#define V6_RT0_SLOTS g_particle_slots
#define V6_RT0_HEAP g_particle_heap_mgr
#define V6_RT0_OEF2_HDR g_effect_oef2_data
#define V6_RT0_OEF2_END g_opus_pool_mem

#define V6_RT0_FN_INIT_DECL opus_ovl_init_no_vram_clear
#define V6_RT0_FN_SHUTDOWN opus_ovl_shutdown
#define V6_RT0_FN_NOOP1 opus_ovl_callback08_stub
#define V6_RT0_FN_NOOP2 opus_ovl_callback3c_stub
#define V6_RT0_FN_NOOP3 opus_ovl_optional_callbacks_stub
#define V6_RT0_FN_BOOT opus_ovl_boot
#define V6_RT0_FN_INIT_SLOT opus_ovl_part_init_slot

#include "../../v6_runtime0.inc.c"
