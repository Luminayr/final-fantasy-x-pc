/* Attack Reels end and Aurochs Reels begin: the particles round Wakka. The including file defines the numbers of the
 * particles: REELS_ATTACK_AURA, REELS_AUROCHS_AURA, REELS_AUROCHS_BALL, REELS_AUROCHS_GROUND (names by role). The
 * includer declares P8PObj, ReelsScene and what else is used here. */
void reels_attack_aura_free(void) {
    particle_mgr_free(&g_particle_mgr, &g_scene->objects[REELS_ATTACK_AURA]);
}

void reels_aurochs_charge_start(void) {
    ReelsScene *scene = g_scene;
    P8PObj *object = &scene->objects[REELS_AUROCHS_AURA];

    particle_mgr_start(&g_particle_mgr, object, REELS_AUROCHS_AURA, 0.4f, 0, 0, 0);
    MMI_COPY_VEC_A3(&object->trans, &scene->origin);
    object->rot.v.y = scene->yaw;
    object->offset.v.z = -5.0f;

    object = &scene->objects[REELS_AUROCHS_BALL];
    particle_mgr_start(&g_particle_mgr, object, REELS_AUROCHS_BALL, 0.08f, 0, 0, 0);
    object->rot.v.y = scene->yaw;
    object->on_tick = effect_caster_weapon_sync_pobj_pos;
}

void reels_aurochs_ground_aura_start(void) {
    ReelsScene *scene = g_scene;
    P8PObj *object = &scene->objects[REELS_AUROCHS_GROUND];

    particle_mgr_start(&g_particle_mgr, object, REELS_AUROCHS_GROUND, 0.2f, 0, 0, 0);
    MMI_COPY_VEC_A3(&object->trans, &scene->origin);
    object->rot.v.y = scene->yaw;
    object->offset.v.z = -17.0f;
}
