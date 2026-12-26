#ifndef OVL_09609_EXTERNS_H
#define OVL_09609_EXTERNS_H
#include "ffx/int64.h"
#include "p8_api.h"

/* Shared extern declarations for overlay container 09609. */
extern u64 g_GsEnvInitPacket[];
extern void *g_ppp_packet_buf;
extern void *g_shape_packet_buf;
extern int g_reels_draw_hook_id;
extern int g_limit_fade_timer;
extern int g_framebuffer_captured;
extern int g_limit_window_visible;
extern unsigned short g_pad_held[];
extern unsigned short g_pad_rept[];
extern unsigned short g_pad_trig[];
extern void reels_slot_draw_symbol(int, int, int, int, int, int, int);
extern void reels_slot_draw_frame_border(int, int, int, int, int, int, int);
extern void effect_caster_weapon_show(void);

#endif /* OVL_09609_EXTERNS_H */
