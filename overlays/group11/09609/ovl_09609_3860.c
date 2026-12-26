#include "scene.h"

#include "ovl_resident.h"
struct Chr;
extern float Ch_GetDataScale(struct Chr *chr);

void effect_caster_weapon_sync_pobj_mtx(P8PObj *particle) {
    struct Chr *chr = effect_caster_weapon_get_handle();
    float scale;

    Ch_ElemGetMatrix(chr, 0, particle->basis.matrix[0]);
    scale = 1000.0f / Ch_GetDataScale(chr);
    sceVu0ScaleVectorXYZ(particle->basis.matrix[0], particle->basis.matrix[0], scale);
    sceVu0ScaleVectorXYZ(particle->basis.matrix[1], particle->basis.matrix[1], scale);
    sceVu0ScaleVectorXYZ(particle->basis.matrix[2], particle->basis.matrix[2], scale);
    effect_caster_weapon_get_pos(particle->trans.f);
}
