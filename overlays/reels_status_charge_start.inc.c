/* The ball in the hand of Wakka takes on a status. The includer declares EffectScript, P8PObj, ReelsScene,
 * TrailVolley and what else is used here. */
void reels_status_charge_start(EffectScript *script) {
    ReelsScene *scene = g_scene;
    TrailVolley *volley = &scene->volley;
    s32 id;
    P8PObj *object;

    volley->mode = script->reg[0].number;
    id = g_status_charge_particle_ids[volley->mode];
    object = &scene->objects[id];
    particle_mgr_start(&g_particle_mgr, object, id, 0.12f, 0, 0, 0);
    volley->source = object;
    object->on_tick = effect_caster_weapon_sync_pobj_pos;
    *(object->rot.f + 1) = scene->yaw;
}
