#include "ovl_resident.h"
extern int D_01B0069C;
extern int D_01B00764;
int effect_apply_stored_damage(void) {

    int a1 = D_01B00764;
    int a0 = D_01B0069C;
    MsSetDamage(a0, a1, 0);
    return 1;
}
