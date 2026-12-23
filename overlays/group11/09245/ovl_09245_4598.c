#include "common.h"

extern void MsScreenOffset(float, float);

void effect_clear_screen_offset(void) {
    MsScreenOffset(0.0f, 0.0f);
}
