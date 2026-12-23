#ifndef OVERLAY_FUNCTIONS_H
#define OVERLAY_FUNCTIONS_H

#include "ee_tables.h"

/* The functions of the effect overlay in memory; [0] is not used. ffxOverlayFunctionAt has the index for an address. */
enum { FFX_OVERLAY_FUNCTIONS = 0x1000 };
extern FfxFunction ffxOverlayFunctions[FFX_OVERLAY_FUNCTIONS];
extern u32 ffxOverlayFunctionCount;

#endif
