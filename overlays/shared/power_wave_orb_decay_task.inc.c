/* Shared: the light that is left where an orb was: it shrinks from 80 to 0 by 8 a frame and goes. The includer declares
 * EgoDecayEffect, EgoTaskCall and what else is used here. */
void power_wave_orb_decay_task(EgoTaskCall *call)
{
    EgoDecayEffect *light = call->context;

    switch (light->state) {
    case 0:
        light->timer = 30;
        light->state++;
    case 1:
        light->remaining -= 8.0f;
        if (light->remaining <= 0.0f) {
            light->remaining = 0.0f;
            light->state = 20;
            power_wave_orb_decay_task(call);
            return;
        }
        break;
    case 20:
        ego_part_free(&light->effect);
        ego_part_stop(&light->effect);
        ego_std_mat_detach(&light->transform);
        ego_std_mat_free(&light->transform);
        ego_vec_detach(&light->scale);
        ego_vec_free(&light->scale);
        ego_node_detach(&light->origin.node);
        ego_node_free(&light->origin.node);
        ego_task_unlink(call->task);
        light->state = 20000;
        break;
    }
    light->timer--;
}
