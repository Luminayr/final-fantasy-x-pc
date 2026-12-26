/* Effect 09490 (Power Shot): fills the table of the caster and the targets, from the battle or, outside of one, from
 * the numbers that are already in it. */
#include "p8_types.h"

struct Chr;

extern P8Targets g_targets;

extern s32 MsGetEff2Chr(int);
extern u8 *MsGetTargetList(int, int *);
extern struct Chr *effect_chr_get_handle(s32);
extern void effect_targets_fill_damage_info(s32, P8Targets *, u8 *);

void effect_targets_init_battle_no_arg(s32 effectKey) {
    P8Targets *targets = &g_targets;

    targets->mode = 0;
    targets->chr = MsGetEff2Chr(effectKey);
    targets->handle = effect_chr_get_handle(targets->chr);
    effect_targets_fill_damage_info(effectKey, targets, MsGetTargetList(effectKey, &targets->count));
}

void effect_targets_init_field_no_arg(void) {
    P8Targets *targets = &g_targets;
    s32 i;

    targets->mode = 1;
    targets->handle = effect_chr_get_handle(targets->chr);
    for (i = 0; i < targets->count; i++) {
        u8 index = targets->ids[i];
        targets->handles[index] = (sptr)effect_chr_get_handle(index);
    }
    targets->list = targets->ids;
}
