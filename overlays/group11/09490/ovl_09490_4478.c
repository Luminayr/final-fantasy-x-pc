#include "ffx/model_work.h"
#include "trail_scene.h"
#include "mdc_draw.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "p1_overlay.h"
extern float Ch_GetDataScale(void *);
typedef float Mtx4[4][4];

extern float Ch_GetScaleX(void *);
extern float Ch_GetScaleY(void *);

#define BLITZ_WEAPON_DRAW blitz_weapon_draw_mdc
#define BLITZ_WEAPON_DRAW_FLAGS 0x1C
#include "../../blitz_weapon_draw.inc.c"
