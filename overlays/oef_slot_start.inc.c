/* Starts part `id` in a slot with position, rotation and scale. The includer declares OefParticleSlot, PARTICLE_PART
 * and what else is used here. */
void particle_slot_start_transform(OefParticleSlot *slot, int id,
    float x, float y, float z, float rx, float ry, float rz,
    float sx, float sy, float sz)
{
    StartParticlePart(&slot->runtime, &g_particle_heap_mgr, &g_particle_cfg_data, id);
    slot->effect.rotation[0] = (int)rx;
    slot->effect.rotation[1] = (int)ry;
    slot->effect.position[0] = x;
    slot->effect.rotation[2] = (int)rz;
    slot->effect.position[1] = y;
    slot->effect.position[2] = z;
    slot->effect.scale[0] = sx;
    slot->effect.scale[1] = sy;
    slot->effect.scale[2] = sz;
    slot->effect.position[3] = 1.0f;
    slot->effect.enabled = 1;
    slot->effect.flag5C = 1;
    slot->effect.scale[3] = 1.0f;
}
