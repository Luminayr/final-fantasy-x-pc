/* The same in 41 overlays (units.json lists them), here for 09664 (not used by a command): puts the task of the
 * effect into the task list, with its first state. */
#include "ego_init.h"

typedef struct EgoEffInit {
    EgoTask task;
    int state;              /* 0x18 */
} EgoEffInit;

extern EgoTaskTag g_task_tag;
extern void ego_effect_task(EgoTaskCall *);

void ego_effect_start_task(EgoEffInit *eff)
{
    ego_task_init(&eff->task, ego_effect_task, eff);
    ego_task_push_back(&g_task_tag, &eff->task);
    eff->state = 0;
}
