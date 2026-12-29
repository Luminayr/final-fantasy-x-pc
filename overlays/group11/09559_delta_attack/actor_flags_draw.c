/* Effect 09559 (Delta Attack): shows and hides the characters of the scene, their shadows and the effects bound to
 * them. An actor with the number 0xFF is an empty place. The two loops for the bound effects do not go on to the next
 * actor: they take the first one every time. */
#include "common.h"
#include "vu0.h"
#include "scene_objects.h"
#ifndef PI
#define PI 3.14159265358979323846
#endif

extern int g_target_count;
extern SceneActor g_caster_actors[3];
extern SceneActor g_target_actors[];

int op_et_bindeff_draw_off(struct Chr *key);
int op_et_bindeff_draw_on(struct Chr *key);
int MsSetChrVisible(int, int);
int MsSetChrShadow(int, int);
float atan2f(float y, float x);

void scene_actors_bindeff_draw_off(SceneActor *actor, int count) {
    while (count-- != 0) {
        if (actor->id != 0xFF) {
            op_et_bindeff_draw_off(actor->handle);
        }
    }
}

void scene_actors_bindeff_draw_on(SceneActor *actor, int count) {
    while (count-- != 0) {
        if (actor->id != 0xFF) {
            op_et_bindeff_draw_on(actor->handle);
        }
    }
}

void scene_targets_set_visible(int visible) {
    int i;
    for (i = 0; i < g_target_count; i++) {
        if (g_target_actors[i].id != 0xFF) {
            MsSetChrVisible(g_target_actors[i].id, visible);
        }
    }
}

void scene_actors_hide_shadows(void) {
    int i;
    for (i = 0; i < g_target_count; i++) {
        MsSetChrShadow(g_target_actors[i].id, 0);
    }
    for (i = 0; i < 3; i++) {
        MsSetChrShadow(g_caster_actors[i].id, 0);
    }
}

void scene_actors_restore_shadows(void) {
    int i;
    for (i = 0; i < g_target_count; i++) {
        MsSetChrShadow(g_target_actors[i].id, -1);
    }
    for (i = 0; i < 3; i++) {
        MsSetChrShadow(g_caster_actors[i].id, -1);
    }
}

u16 atan2_to_u16_angle(float y, float x) {
    return (u16)vu0m_ftoi(atan2f(y, x) * 32768.0f / PI);
}
