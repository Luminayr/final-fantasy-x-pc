#include "scene_objects.h"

#include "ovl_resident.h"

struct Chr;
struct Vec4;
unsigned short Ch_GetNbElem(void *);
void Ch_ElemGetPos(struct Chr *chr, int bone, struct Vec4 *in, struct Vec4 *out);
SceneSlot80 *scene_slot80_pool_alloc(void);
void scene_sprite_step_anim(SceneSlot80 *, ShapeFrame *);

/* Puts up to `count` sprites on random bones of the actor. */
void scene_sprite_pool_spawn_on_bones(SceneActor *actor, ShapeAnimation *animation, int count, float scale)
{
    int boneCount;
    SceneSlot80 *sprite;
    float random;

    boneCount = Ch_GetNbElem(actor->handle);
    while (--count != -1) {
        sprite = scene_slot80_pool_alloc();
        if (sprite == 0) {
            break;
        }
        sprite->inViewSpace = 0;
        sprite->cb = scene_sprite_step_anim;
        sprite->animation = animation;
        sprite->color = 0x40808080;
        random = frnd() - 1.0f;
        sprite->frame = 0;
        sprite->timer = 0;
        sprite->scale = scale * random;
        sprite->rotation = MsRnd();
        random = frnd() - 1.0f;
        Ch_ElemGetPos(actor->handle, (int)(random * (float)boneCount), 0, (struct Vec4 *)sprite->pos);
        sprite->pos[3] = 1.0f;
    }
}
