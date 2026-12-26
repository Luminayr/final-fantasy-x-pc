#include "energy_ray_short.h"
#include "ovl_resident.h"

extern int g_update_paused;
extern int g_target_model_kind;
extern float g_beam_sweep_vec[4];
extern float g_beam_sweep_start[4];
extern float g_beam_aim_pos_vec[4];

void energy_ray_short_beam_motion_task(EgoTaskCall *call)
{
    float sweep[4];
    EnergyRayShortBeam *beam = call->context;

    if (g_update_paused != 0) {
        return;
    }

    beam->rotation.v.x += beam->spin[0];
    beam->rotation.v.y += beam->spin[1];
    beam->rotation.v.z += beam->spin[2];

    sceVu0ScaleVector(sweep, g_beam_sweep_vec, beam->emitter.elapsedSquared);
    sweep[3] = 0.0f;
    /* Both branches do the same. */
    if (g_target_model_kind == 1) {
        sceVu0AddVector(g_beam_aim_pos_vec, g_beam_sweep_start, sweep);
    } else {
        sceVu0AddVector(g_beam_aim_pos_vec, g_beam_sweep_start, sweep);
    }

    switch (beam->state) {
    case ENERGY_BEAM_SWEEPS:
        if (beam->emitter.elapsedSquared > 0.75f) {
            beam->laser.stripOpacity -= 0.15f;
        }
        if (beam->laser.stripOpacity < 0.0f) {
            beam->laser.stripOpacity = 0.0f;
            beam->state = ENERGY_BEAM_WAIT_END;
            beam->emitter.recording = 0;
            beam->laser.stripOpacity = 0.0f;
            beam->time = 0.0f;
        }
        break;
    case ENERGY_BEAM_WAIT_END:
        beam->time += 0.033333335f;
        if (beam->time >= 2.0f) {
            ego_node_detach(&beam->laser.node);
            ego_lzr_free(&beam->laser);
            ego_task_unlink(&beam->motionTask);
        }
        break;
    }
}
