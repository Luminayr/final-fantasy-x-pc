/* Effect 09559 (Delta Attack): one frame of a sprite, its animation and its motion. It ends with the last picture of
 * the animation or when it has become too small to be seen. */
#include "scene_objects.h"

void scene_sprite_step_anim(SceneSlot80 *sprite, ShapeFrame *shapeFrame) {
    sprite->timer += 0x200;
    if (sprite->timer >= shapeFrame->duration) {
        sprite->timer -= shapeFrame->duration;
        sprite->frame++;
        if (sprite->frame >= sprite->animation->packetCount) {
            sprite->animation = 0;
        }
    }
}

void scene_sprite_step_motion(SceneSlot80 *sprite) {
    sprite->scale += sprite->scaleVel;
    if (sprite->scale < 0.002) {
        sprite->animation = 0;
    } else {
        sprite->scaleVel += sprite->scaleAcc;
        sprite->pos[0] += sprite->vel[0];
        sprite->pos[1] += sprite->vel[1];
        sprite->pos[2] += sprite->vel[2];
        sprite->vel[0] += sprite->acc[0];
        sprite->vel[1] += sprite->acc[1];
        sprite->vel[2] += sprite->acc[2];
    }
}
