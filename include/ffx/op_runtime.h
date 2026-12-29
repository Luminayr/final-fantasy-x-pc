#ifndef FFX_OP_RUNTIME_H
#define FFX_OP_RUNTIME_H

/* The state of the test loop of op: pause, single frames, chosen slot (OpRuntimeState). */

#include "common.h"

/* g_OpRuntimeState is cleared as a single 0xa0-byte block during OP initialization.
 * debugMode has a symbol of its own, g_OpDebugMode. Nothing in the program sets debugMode, standalone or initTestPrint
 * to anything but 0; perhaps the development code at 0x02000000 did, which is not on the disc. */
typedef struct OpRuntimeState {
    union {
        u8 pauseMasks[2];
        struct {
            s8 paused;                  /* switched by a button, */
            s8 pauseHeld;               /* 0 while the button for single frames is pressed; the pause needs both */
        };
    };
    u8 pad02[4];
    s16 slotRow;                /* slot chosen in the list of opu_debug_check */
    u16 slotList;               /* 0 or 1, index of slots.lists */
    u16 runFrames16;            /* frames without pause since the restart */
    s8 b0C;                     /* switched by a button; selects what op_loop_ffx_after shows */
    s8 userNameMatch;           /* seven-byte prefix checked against g_OpUserNameYonishi */
    s8 debugCamera;
    u8 pad0F[1];
    union {
        s8 debugMode;           /* cleared without FFXIsDebug; tests with files of the host */
        s8 mirror;
    };
    s8 b11;                     /* reset by overlay initialization */
    u8 pad12[2];
    union {
        s8 standalone;          /* set from outside, kept only on a PC: no battle effects and no debug mode */
        s8 primary;
    };
    s8 fileReadEnabled;         /* op_file_read does nothing without it */
    u8 pad16[2];
    int cameraHandle;
    union {
        s32 showTestText;
        s32 initTestPrint;      /* op_init_ffx prints a test text */
    };
    u8 pad20[0x14];
    s32 lastEffectKey;          /* also g_OpuLastEffectKey: the last one of opu_init, passed to effect.start again */
    u8 pad38[6];
    s8 targetIndex;             /* character the debug camera looks at */
    union {
        s8 b3F;
        s8 debugControls;       /* the pad controls the effects, the debug menu is off */
    };
    s32 runFrames;
    u8 debugMode44;
    s8 targetDrawIndex;
    u8 pad46[0x5A];
} OpRuntimeState;

extern OpRuntimeState g_OpRuntimeState;

#endif
