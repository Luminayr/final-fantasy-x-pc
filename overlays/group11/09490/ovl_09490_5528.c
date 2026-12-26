#include "common.h"
#include "p8_api.h"

extern void Ch_ClothReset(void *);

void effect_target_cloth_reset_with_norm(s32 target) {
    Ch_ClothReset(effect_target_get_handle(target));
}
