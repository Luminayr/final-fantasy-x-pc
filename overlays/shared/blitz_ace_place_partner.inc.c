/* Blitz Ace: puts the partner (target 2) at the origin of the scene and turns him. Used by 09437 and 09494 (under
 * water). The includer has included scene.h. */
void blitz_ace_place_partner(void)
{
    BlitzAceWork *work = g_scene_work;
    float yaw;
    struct Chr *partner;

    effect_target_set_pos(2, work->origin.f);
    yaw = wrapped_angle(work->yaw + 2.3561945f);
    partner = effect_target_get_handle(2);
    Ch_SetDirF(partner, wrapped_angle(4.712389f - yaw));
}
