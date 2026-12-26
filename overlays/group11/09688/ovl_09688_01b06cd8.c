#include "mdc_draw.h"
#include "vu0.h"

#include "ovl_resident.h"
#include "p8_api.h"

extern MdcHdr *g_weapon_mdc;

extern float Ch_GetDataScale(void *chr);
extern float Ch_GetScaleX(void *chr);
extern float Ch_GetScaleY(void *chr);

#define BLITZ_WEAPON_DRAW blitz_weapon_draw_mdc_underwater
#define BLITZ_WEAPON_DRAW_FLAGS 0x21C
#include "../../blitz_weapon_draw.inc.c"
