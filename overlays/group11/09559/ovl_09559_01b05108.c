/* Effect 09559 (Delta Attack): puts the characters back where they stood in the battle. */
#include "p8_math.h"
#include "scene_objects.h"

int MsSetChrPos(int, float *);
int MsSetChrDirF(int, float);

void scene_actors_restore_battle_pos(SceneActor *actor, int count) {
    while (count-- != 0) {
        MsSetChrPos(actor->id, actor->battlePos.pos);
        MsSetChrDirF(actor->id, (float)actor->battleYaw * PI * 3.0517578125e-5f);
        actor++;
    }
}
