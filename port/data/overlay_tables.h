#ifndef OVERLAY_TABLES_H
#define OVERLAY_TABLES_H

/* What port/overlays/overlay_tables.c holds, see docs/OVERLAYS.md. */
#include "ee_tables.h"

/* One C file: variables that point to what the file takes from the overlay, and its functions with their offsets */
typedef struct OvlUnit {
    u32 slot, slots;
    u32 function, functions;
} OvlUnit;

/* A C file in an overlay */
typedef struct OvlPlace {
    u32 start;       /* address of its first function */
    u32 unit;
    u32 addresses;   /* where in ovlAddresses the values of its slots begin */
} OvlPlace;

typedef struct OvlOverlay {
    s32 file;        /* number in the disc's group 0x11 */
    u32 place, places;
} OvlOverlay;

extern void **const ovlSlots[];
extern const FfxFunction ovlFunctions[];     /* offset in the C file, function */
extern const FfxFunction ovlResident[];      /* functions of the executable, by address */
extern const u32 ovlResidentCount;
extern const OvlUnit ovlUnits[];
extern const u32 ovlAddresses[];
extern const OvlPlace ovlPlaces[];
extern const OvlOverlay ovlOverlays[];
extern const u32 ovlOverlayCount;

#endif
