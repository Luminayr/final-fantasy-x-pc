/* Effect 09635 (Hellbiter): turns a target to an angle that is counted the other way round, from 270 degrees; and
 * finds a point of a target. */
#include "common.h"
#include "p8_api.h"
#include "ovl_resident.h"
#include "p8_math.h"

struct Chr;
float Ch_GetJimen(void *chr);
void Ch_GetPos(void *chr, float *x, float *y, float *z);

void effect_target_set_rot(int index, float yaw);
float effect_target_get_height(int a0);

void hellbiter_set_target_yaw(int index, float yaw)
{
    yaw = wrapped_angle(4.712389f - yaw);
    effect_target_set_rot(index, yaw);
}

/* The point of the target that hellbiter_target_get_pos returns, its parameter `mode`. */
enum TargetPosition {
    TARGET_POSITION_ROOT = 0,
    TARGET_POSITION_HEIGHT_6 = 1,           /* x and z of the root, y of position 6 */
    TARGET_POSITION_HALF_HEIGHT = 2,        /* half the height of the target above position 6 */
    TARGET_POSITION_GROUND = 3,
    TARGET_POSITION_10 = 4,                 /* position 0x10 of the model */
    TARGET_POSITION_11 = 5,
    TARGET_POSITION_10_GROUND = 6,          /* on the ground below position 0x10 */
    TARGET_POSITION_11_GROUND = 7
};

void hellbiter_target_get_pos(int target, float *pos, int mode)
{
    float point[4];
    void *chr;
    float height;

    chr = effect_target_get_handle(target);
    Ch_GetPos(chr, &pos[0], &pos[1], &pos[2]);
    switch (mode) {
    case TARGET_POSITION_ROOT:
        break;
    case TARGET_POSITION_HEIGHT_6:
        Ch_OptposGet(chr, 6, point);
        pos[1] = point[1];
        break;
    case TARGET_POSITION_HALF_HEIGHT:
        height = effect_target_get_height(target);
        Ch_OptposGet(chr, 6, point);
        pos[1] = point[1] - height * 0.5f;
        break;
    case TARGET_POSITION_GROUND:
        pos[1] = Ch_GetJimen(chr);
        break;
    case TARGET_POSITION_10:
        Ch_OptposGet(chr, 0x10, pos);
        break;
    case TARGET_POSITION_11:
        Ch_OptposGet(chr, 0x11, pos);
        break;
    case TARGET_POSITION_10_GROUND:
        Ch_OptposGet(chr, 0x10, pos);
        pos[1] = Ch_GetJimen(chr);
        break;
    case TARGET_POSITION_11_GROUND:
        Ch_OptposGet(chr, 0x11, pos);
        pos[1] = Ch_GetJimen(chr);
        break;
    }
    pos[3] = 1.0f;
}
