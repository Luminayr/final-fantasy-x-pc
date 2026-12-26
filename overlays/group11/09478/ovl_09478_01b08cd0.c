#include "common.h"
#include "p8_api.h"
#include "p8_math.h"

struct Chr;
extern void Ch_SetRot(struct Chr *, float);

void effect_target_set_rot(s32 target, float rot) {
    Ch_SetRot(effect_target_get_handle(target), rot);
}

void effect_target_set_yaw(s32 target, float yaw) {
    yaw = wrapped_angle(4.7123889923095703f - yaw);
    effect_target_set_rot(target, yaw);
}
