/* Effect 09711: takes the place, direction and size of a character from the battle. The scale for the particles is
 * smaller for characters that are larger than 25 units. */
#include "common.h"

#include "ovl_resident.h"
#include "scene_objects.h"

struct Chr;
float MsGetChrHeight(int);
int MsGetChrScale(int, float *);
float Ch_GetDataScale(void *);

void scene_actor_init_from_chr(SceneActor *actor)
{
    float chrScale[4];
    int yaw;

    if (actor->id == 255) {
        return;
    }
    actor->handle = MsGetChrHandle(actor->id);
    MsGetChrPos(actor->id, actor->battlePos.pos);
    actor->position.quad = actor->battlePos.quad;
    Ch_GetRootGlobalMatrix(actor->handle, actor->battleMtx);
    sceVu0CopyMatrix(actor->mtx.f, actor->battleMtx);
    yaw = (int)(MsGetChrBtlDir(actor->id) * 32768.0f / 3.1415927f);
    actor->yaw = yaw;
    actor->battleYaw = yaw;
    actor->width = MsGetChrWidth(actor->id);
    actor->height = MsGetChrHeight(actor->id);
    if (actor->height < actor->width) {
        actor->scale = actor->width;
    } else {
        actor->scale = actor->height;
    }
    if (actor->scale > 25.0f) {
        actor->scale = (float)(0.025 / (double)actor->scale);
    } else {
        /* 0.025 / 25 */
        actor->scale = 0.001f;
    }
    MsGetChrScale(actor->id, chrScale);
    actor->baseScale = actor->scale = actor->scale * (Ch_GetDataScale(actor->handle) * chrScale[1]);
}
