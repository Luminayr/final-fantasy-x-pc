#include "ego_init.h"
#include "paired_effect.h"
#include "power_wave_steps.h"

static inline void power_wave_side_beam_step(EgoTaskCall *call, SideEffect *beam)
{
    switch (beam->state) {
    case POWER_WAVE_BEAM_RAMP:
        beam->timer = 5;
        beam->state++;
    case POWER_WAVE_BEAM_RAMPS:
        if (beam->timer <= 0) {
            PairPalette *path = &g_beam_path_cfgs[beam->side];
            path->f24 += 0.05f;
            if (path->f24 >= 0.7f) {
                beam->state = POWER_WAVE_BEAM_HOLD;
                power_wave_side_beam_step(call, beam);
                return;
            }
        }
        break;
    case POWER_WAVE_BEAM_HOLD:
        beam->timer = 30;
        beam->count = 1;
        beam->state++;
    case POWER_WAVE_BEAM_HOLDS:
        if (beam->timer <= 0) {
            if (beam->count == 0) {
                beam->state = POWER_WAVE_BEAM_WAIT_FADE;
                power_wave_side_beam_step(call, beam);
                return;
            }
            beam->count--;
            beam->timer = 15;
        }
        break;
    case POWER_WAVE_BEAM_WAIT_FADE:
        beam->timer = 14;
        beam->state++;
        break;
    case POWER_WAVE_BEAM_START_FADE:
        if (beam->timer <= 0) {
            beam->fade = 1.0f;
            beam->state++;
            power_wave_side_beam_step(call, beam);
            return;
        }
        break;
    case POWER_WAVE_BEAM_FADES:
        /* The colors are multiplied again in each frame, so they are dark long before the 20 frames are over. */
        beam->fade -= 0.05f;
        if (beam->fade <= 0.0f) {
            ego_node_detach(&beam->emitter.node);
            ego_node_free(&beam->emitter.node);
            beam->state = POWER_WAVE_BEAM_END;
            power_wave_side_beam_step(call, beam);
            return;
        } else {
            g_beam_path_cfgs[beam->side].col[0] = (u8)((float)g_beam_path_cfgs[beam->side].col[0] * beam->fade);
            g_beam_path_cfgs[beam->side].col[1] = (u8)((float)g_beam_path_cfgs[beam->side].col[1] * beam->fade);
            g_beam_path_cfgs[beam->side].col[2] = (u8)((float)g_beam_path_cfgs[beam->side].col[2] * beam->fade);
            g_beam_path_cfgs[beam->side].col[3] = (u8)((float)g_beam_path_cfgs[beam->side].col[3] * beam->fade);
            g_beam_path_cfgs[beam->side].col[4] = (u8)((float)g_beam_path_cfgs[beam->side].col[4] * beam->fade);
            g_beam_path_cfgs[beam->side].col[5] = (u8)((float)g_beam_path_cfgs[beam->side].col[5] * beam->fade);
            g_beam_path_cfgs[beam->side].col[6] = (u8)((float)g_beam_path_cfgs[beam->side].col[6] * beam->fade);
            g_beam_path_cfgs[beam->side].col[7] = (u8)((float)g_beam_path_cfgs[beam->side].col[7] * beam->fade);
        }
        break;
    case POWER_WAVE_BEAM_END:
        ego_task_unlink(call->task);
        beam->state = POWER_WAVE_FINISHED;
        break;
    }
    beam->timer--;
}

void power_wave_side_beam_task(EgoTaskCall *call)
{
    power_wave_side_beam_step(call, call->context);
}
