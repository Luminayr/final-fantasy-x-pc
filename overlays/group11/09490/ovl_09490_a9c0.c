/* Effect 09490 (Power Shot): runs the script of the scene up to the next command that waits. It stands still while
 * the game does. */
#include "effect_script.h"
#include "ovl_resident.h"

extern EffectScriptOpcode g_effect_script_opcode_handlers[];


s32 effect_script_run_gated(EffectScript *script) {
    EffectScriptWord *pc;

    if (Sg_GetCurExecFrames() == 0) {
        return 0;
    }

    pc = script->pc;
    while (script->state == EFFECT_SCRIPT_RUNNING) {
        pc = g_effect_script_opcode_handlers[pc->opcode](script, pc);
    }
    script->pc = pc;

    switch (script->state) {
        case EFFECT_SCRIPT_STOPPED:
            return 1;
        case EFFECT_SCRIPT_WAIT_FRAMES:
            if (script->wait != EFFECT_SCRIPT_FOREVER) {
                script->wait--;
                if (script->wait == 0) {
                    script->state = EFFECT_SCRIPT_RUNNING;
                }
            }
            break;
        case EFFECT_SCRIPT_WAIT_CALLBACK:
            script->onWait(script);
            break;
        default:
            return 0;
    }
    if (script->onTick != 0) {
        script->onTick(script);
    }
    return 0;
}
