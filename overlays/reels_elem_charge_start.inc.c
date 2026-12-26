/* The ball in the hand of Wakka takes on an element: 0 fire, 1 thunder, 2 ice, 3 water, as the scripts of the four
 * shots pass it on. The including file defines REELS_ICE_CHARGE, the particle that ice has in addition, and declares
 * EffectScript, P8PObj, ReelsScene, TrailGroup and what else is used here. */
void reels_elem_charge_start(EffectScript *script) {
    ReelsScene *scene = g_scene;
    TrailGroup *group = &scene->group;
    s32 id;
    P8PObj *object;

    group->mode = script->reg[0].number;
    id = g_elem_charge_particle_ids[group->mode];
    object = &scene->objects[id];
    particle_mgr_start(&g_particle_mgr, object, id, 0.1f, 0, 0, 0);
    object->on_tick = effect_caster_weapon_sync_pobj_pos;
    *(object->rot.f + 1) = scene->yaw;
    if (group->mode == 2) {
        object = &scene->objects[REELS_ICE_CHARGE];
        particle_mgr_start(&g_particle_mgr, object, REELS_ICE_CHARGE, 0.06f, 20, 0, 0);
        object->mode = 2;
        object->on_tick = effect_caster_weapon_sync_pobj_mtx;
    }
    group->source = object;
}
