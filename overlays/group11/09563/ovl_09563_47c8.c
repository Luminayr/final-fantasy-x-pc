/* 09563: hides or shows all characters. The hide bit is that of the effects, the event and the battle have their own. */
#include "common.h"

#include "ovl_resident.h"

extern int op_get_chrhd_all_list(struct Chr **);


void event_hide_all_chr_effects(void)
{
    struct Chr *chrs[256];
    int count = op_get_chrhd_all_list(chrs);
    int i;
    for (i = 0; i < count; i++) {
        Ch_SetHideEffect(chrs[i], 1);
    }
}

void event_show_all_chr_effects(void)
{
    struct Chr *chrs[256];
    int count = op_get_chrhd_all_list(chrs);
    int i;
    for (i = 0; i < count; i++) {
        Ch_SetHideEffect(chrs[i], 0);
    }
}
