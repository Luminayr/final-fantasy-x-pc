/* Shared: the particle at every target. */
#include "common.h"

#include "ovl_resident.h"
#include "types/Elem3900.h"

extern int g_target_count;
extern u8 *g_target_ids;
extern int g_effect_id;
extern int g_hit_target_count;
extern int g_hit_started_count;
int death_fury_ppp_start_part(Slot80 *p, void *pos);

int reaper_targets_init(Elem3900 *p)
{
    int flag;
    int i;

    g_hit_target_count = g_target_count;
    g_hit_started_count = 1;
    for (i = 0; i < g_hit_target_count; i++, p++) {
        int id = g_target_ids[i];
        int a = g_effect_id;
        p->chrId = id;
        MsGetDamageStatus(a, id, &flag, 0, 0, 0, 0, 0);
        p->framesLeft = 35;
        p->damageStatus = flag & 1;
        Ch_OptposGet(MsGetChrHandle(p->chrId), 0x10, p->position);
        death_fury_ppp_start_part(&p->part, p->position);
    }
    return 1;
}
