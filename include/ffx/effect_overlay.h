#ifndef FFX_EFFECT_OVERLAY_H
#define FFX_EFFECT_OVERLAY_H

/* Head of a battle effect overlay: its script and its entry functions. */

#include "common.h"

/* ATEL event script of the effect, not the EffectScript VM of overlays/effect_script.h.
 * 532 group 11 overlays contain three sections with the script at +0x10.
 * Overlay 09252 has a non-null pointer but a different payload layout. */
typedef struct BattleEffectScript {
    u32 sectionCount;
    s32 scriptOffset;
    s32 requestTableOffset;
} BattleEffectScript;

/* Slots at +8, +0x14 and +0x18 include integer-returning and bare return stubs.
 * The resident code does not establish a common call signature. */
typedef union BattleEffectEntry {
    EE_PTR(int (void)) withResult;
    EE_PTR(void (void)) withoutResult;
    EE_PTR(void (int effectId)) withEffectId; /* +0x20, called by MsEffectForceFree */
} BattleEffectEntry;

/* Names describe the call sites in Sg_Main. Either phase can advance a scene. */
enum BattleEffectPhase {
    EFFECT_BEFORE_CAMERA = 0,
    EFFECT_DRAW_PASS = 1
};

/* Common 0x40-byte EE prefix. Some overlays replace both phase callbacks
 * after loading. Only Opus images continue with OpusPoolCallbacks. */
typedef struct BattleEffectOverlay {
    EE_PTR(int (int effectId)) start;
    EE_PTR(int (int)) release; /* DEBT(TYPE): event cleanup needs the int return convention, but ignores the result. */
    BattleEffectEntry callback08;
    EE_PTR(void (int)) beforeCamera;
    EE_PTR(void (int)) drawPass;
    BattleEffectEntry callbacks14[2];
    EE_PTR(BattleEffectScript) script;
    BattleEffectEntry callbacks20[8]; /* optional vectors at 0x20 through 0x3c */
} BattleEffectOverlay;

/* The table of the overlay in this file of the disc. The file itself is still read to 0x01B00000: it holds data as well. */
BattleEffectOverlay *ffxEffectOverlay(int file);
void ffxEffectOverlayRead(void);          /* the file is in memory: fill the variables of the overlay's C files from it */

#endif
