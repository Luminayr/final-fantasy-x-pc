/* tu_286 0x266eb8-0x266ee8: low; unk_266A48; split at 0x266eb8: flag split: func_00266EB8 needs -fno-schedule-insns -fno-schedule-insns2 (config/cflags.txt), the functions before it do not; split at 0x266ee8: flag split: func_00266EE8 does not build with the flags of func_00266EB8 (config/tu_map.tsv) */
#include "common.h"
#include "ffx/particle_vector.h"
#include "ffx/particle_abm_ext.h"
#include "ffx/particle_entry.h"
#include "ffx/status_history.h"
#include "ffx/particle_light.h"
#include "ffx/particle_tables.h"
#include "ffx/particle_work_ext.h"


void pppCallbackListAdd(ObjTable *tbl, ListNode *node, ListCallback cb, void *context)
{
    ListNode *tail = EE_GET(struct ListNode *, tbl->next);
    int count = tbl->u.head.count;

    node->prev = EE_PUT(tbl);
    count++;
    tail->prev = EE_PUT(node);
    tbl->u.head.count = count;
    node->callback = EE_PUT(cb);
    node->u.context = EE_PUT(context);
    node->next = EE_PUT(tail);
    tbl->next = EE_PUT(node);
}
