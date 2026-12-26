/* Effect 09559 (Delta Attack): takes over a character of the battle: its place, direction and matrix, and a scale
 * that makes characters of more than 25 units smaller. */
#include "common.h"
#include "p8_math.h"

#include "ovl_resident.h"
#include "externs.h"
#include "scene_objects.h"

struct Chr;
void *Ch_GetRootGlobalMatrix(struct Chr *chr, void *src);
float MsGetChrBtlDir(int);
float MsGetChrWidth(int);
float MsGetChrHeight(int);
int MsGetChrScale(int, float *);
float Ch_GetDataScale(void *);

void scene_actor_init_from_chr(SceneActor *actor)
{
    float chrScale[4];

    if (actor->id != 0xFF) {
        actor->handle = MsGetChrHandle(actor->id);
        MsGetChrPos(actor->id, actor->battlePos.pos);
        actor->position.quad = actor->battlePos.quad;
        Ch_GetRootGlobalMatrix(actor->handle, actor->battleMtx);
        sceVu0CopyMatrix(actor->mtx.f, actor->battleMtx);
        actor->battleYaw = actor->yaw = (int)(MsGetChrBtlDir(actor->id) * 32768.0f / PI);
        actor->width = MsGetChrWidth(actor->id);
        actor->height = MsGetChrHeight(actor->id);
        if (actor->height < actor->width) {
            actor->scale = actor->width;
        } else {
            actor->scale = actor->height;
        }
        if (actor->scale > 25.0f) {
            if (g_is_battle_565_0 != 0) {
                actor->scale = 0.025 / (double)actor->scale;
            } else if (g_is_battle_566_0 != 0) {
                actor->scale = 0.025 / (double)actor->scale;
            } else if (g_is_battle_395_70 != 0) {
                actor->scale = 0.0005f;
            } else {
                actor->scale = (0.025 / (double)actor->scale) * 0.66f;
            }
        } else {
            actor->scale = 0.001f; /* 0.025 / 25 */
        }
        MsGetChrScale(actor->id, chrScale);
        actor->baseScale = actor->scale = actor->scale * (Ch_GetDataScale(actor->handle) * chrScale[1]);
    }
}
