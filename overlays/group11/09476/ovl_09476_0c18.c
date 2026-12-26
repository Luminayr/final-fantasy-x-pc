#include "p8_motion.h"
#include "effect_script.h"
#include "common.h"

#include "wakizashi.h"
#include "p8_api.h"

extern EffectScript g_scene_script;
extern P8Motion g_caster_motion_seq;

extern void wakizashi_cleanup_stub(void);

void wakizashi_script_task(P8Task *task)
{
    WakizashiScene *scene = g_scene;
    int script_done = effect_script_run(&g_scene_script);
    int motion_done = effect_motion_seq_update(&g_caster_motion_seq);

    if (script_done != 0 && motion_done != 0) {
        scene->scriptDone = 1;
        wakizashi_cleanup_stub();
        effect_task_free(task);
    }
}
