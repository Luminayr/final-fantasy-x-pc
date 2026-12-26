/* Shared: keeps a particle at the tip of the sword. */
#include "p8_types.h"

#include "ovl_resident.h"
typedef float sceVu0FMATRIX[4][4];
typedef float sceVu0FVECTOR[4];

extern float Ch_GetDataScale(struct Chr *);
extern void *effect_target_get_weapon_handle(int, int);

void energy_rain_track_sword_tip(P8PObj *particle)
{
    sceVu0FMATRIX matrix;
    sceVu0FVECTOR tip;
    void *weapon;
    float scale;

    weapon = effect_target_get_weapon_handle(-1, 0);
    Ch_ElemGetMatrix(weapon, 0, matrix);
    scale = 1000.0f / Ch_GetDataScale(weapon);
    sceVu0ScaleVectorXYZ(matrix[0], matrix[0], scale);
    sceVu0ScaleVectorXYZ(matrix[1], matrix[1], scale);
    sceVu0ScaleVectorXYZ(matrix[2], matrix[2], scale);
    tip[0] = 0.0f;
    tip[1] = 7.0f;
    tip[2] = 0.0f;
    tip[3] = 1.0f;
    sceVu0ApplyMatrix(particle->trans.f, matrix, tip);
}
