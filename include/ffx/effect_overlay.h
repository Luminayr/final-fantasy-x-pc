#ifndef FFX_EFFECT_OVERLAY_H
#define FFX_EFFECT_OVERLAY_H

#include "common.h"

/* Group 0x11 files share a single load address in EE main memory. */
enum {
    BATTLE_EFFECT_OVERLAY_ADDR = 0x01B00000,
    BATTLE_EFFECT_GROUP = 0x11,
    BATTLE_EFFECT_ID_LIMIT = 0x400
};

/* BtlChr.effectState. Event overlays use the subset for reading, running
 * and releasing the same buffer, skipping the battle motion steps. */
enum BattleEffectStateId {
    EFFECT_STATE_IDLE = 0,
    EFFECT_STATE_READING = 1,
    EFFECT_STATE_WAIT_MOTION = 2,
    EFFECT_STATE_WAIT_READY = 3,
    EFFECT_STATE_RUNNING = 4,
    EFFECT_STATE_READY = 5,
    EFFECT_STATE_RELEASE = 6,
    EFFECT_STATE_MOTION_RETURN = 7,
    EFFECT_STATE_WEAPON_MOTION = 8,
    EFFECT_STATE_WEAPON_FADE = 9,
    EFFECT_STATE_WEAPON_READ = 10,
    EFFECT_STATE_START = 11,
    EFFECT_STATE_WAIT_LIMIT = 12,
    EFFECT_STATE_LIMIT_FADE = 13,
    EFFECT_STATE_RETRY_READ = 14,
    EFFECT_STATE_ATTACK_WAIT = 15
};

/* BattleEffectKey.kind identifies the owner of the completion callback. */
enum BattleEffectKind {
    EFFECT_KIND_CHARACTER = 1,
    EFFECT_KIND_MAGIC = 2,
    EFFECT_KIND_STATUS = 3,
    EFFECT_KIND_DEATH = 4,
    EFFECT_KIND_CAST = 5,
    EFFECT_KIND_NORMAL = 7,
    EFFECT_KIND_HIT = 8,
    EFFECT_KIND_REFLECT = 9,
    EFFECT_KIND_ENCOUNTER = 10,
    EFFECT_KIND_CRITICAL = 12,
    EFFECT_KIND_WEAPON = 13,
    EFFECT_KIND_NEXT = 14,
    EFFECT_KIND_STONE = 15,
    EFFECT_KIND_EVENT = 0x80
};

/* ATEL event script of the effect, not the EffectScript VM of overlays/shared/script/effect_script.h.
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
    EE_PTR(struct RcefMainCtx) debugContext;  /* +0x3c, published by rcefMainInit for PC debugging */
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
