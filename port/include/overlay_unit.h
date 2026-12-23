#ifndef OVERLAY_UNIT_H
#define OVERLAY_UNIT_H

/* Included before each C file of an effect overlay (-include). Many overlays define the same names with other contents, and one
 * C file serves many overlays, at other addresses. So each file gets names of its own: what it takes from the overlay is reached
 * through variables that the loader sets (port/platform/overlay.c). `extern T D_01B05B50[];` becomes a pointer to the array and
 * `D_01B05B50[1]` reads through it. See docs/OVERLAYS.md.
 *
 * The build defines FFX_OVERLAY_PREFIX, the start of the names, FFX_OVERLAY_BIND, the generated header with the names of the
 * files of one folder, and FFX_OVERLAY_UNIT, which of them this is. */
#include "port_symbol.h"

#define FFX_OVERLAY_PASTE2(a, b) a##b
#define FFX_OVERLAY_PASTE(a, b) FFX_OVERLAY_PASTE2(a, b)
#define FFX_OVERLAY_NAME(name) FFX_OVERLAY_PASTE(FFX_OVERLAY_PREFIX, name)
/* in `extern T name __asm__(OVERLAY_SYMBOL("D_01B05B50"))` */
#define OVERLAY_SYMBOL(name) PORT_STR(__USER_LABEL_PREFIX__) PORT_STR(FFX_OVERLAY_PREFIX) name

#include FFX_OVERLAY_BIND

/* effect_test.c: the game's functions, except in the test of the effects */
#define Ch_GetWaitMotion ffxEffectWaitMotion
#define MsGetWeaponHandle ffxEffectWeapon
#define MsGetChrModelID ffxEffectModel
#define Sg_GetSuimen ffxEffectWaterLevel

#endif
