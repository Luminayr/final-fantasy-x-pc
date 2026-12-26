/* Effect 09559 (Delta Attack): sets the draw situation of all targets. */
#include "scene_objects.h"

extern int g_target_count;
extern SceneActor g_target_actors[];

void scene_actor_set_draw_situation(struct Chr *, int);

void scene_targets_set_draw_situation(int situation) {
    int i;
    for (i = 0; i < g_target_count; i++) {
        /* The callee wants the actor and takes the character's second word for a character: on the PS2 this sets a byte in low
         * memory and nothing else. */
        EE_ONLY(scene_actor_set_draw_situation((&g_target_actors[i])->handle, situation);)
    }
}
