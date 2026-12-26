#include "common.h"
#include "p8_api.h"

struct Chr;
extern float Ch_GetThicknessBtl(struct Chr *chr);
extern float Ch_GetScaleZ(struct Chr *);

float effect_target_get_thickness(s32 target) {
    struct Chr *x = effect_target_get_handle(target);

    return Ch_GetThicknessBtl(x) * Ch_GetScaleZ(x);
}
