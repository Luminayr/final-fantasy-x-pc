#include "common.h"
#include "p8_api.h"

struct Chr;
struct T6_PackBuf;
extern struct T6_PackBuf *g_caster_hsv_palette;
extern void Ch_ClutCreate(void *);
extern void op_chara_hsv_make(struct Chr *chr, struct T6_PackBuf *buf);

void boss_hsv_death_init_hsv(void)
{
    void *chr = effect_target_get_handle(-1);
    Ch_ClutCreate(chr);
    op_chara_hsv_make(chr, g_caster_hsv_palette);
}
