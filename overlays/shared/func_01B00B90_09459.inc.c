/* Fire Breath: one puff of smoke. It starts at a particle of the stream, flies on with a small part of its speed,
 * rises and grows. Angle and size are random. The includer defines SHARED_FN, SHARED_S1, VEC3_COPY and VEC3_SCALE_L,
 * and declares RcefObj, W3Task and what else is used here. */
void SHARED_FN(RcefObj *obj)
{
    RcefObj *source = (RcefObj *)obj->task.frame[obj->task.sp].count;
    float v[8];
    float angle;
    float size;
    float lift;
    float factor;

    angle = (float)rand() * 4.656612873077393e-10f * 360.0f;
    size = (float)rand() * 4.656612873077393e-10f * 0.15f + 0.15f;
    obj->flagsBC |= 0x4000;
    VEC3_COPY(v, source->pos);
    VEC3_COPY(&v[4], source->vel);
    factor = 0.06f;
    VEC3_SCALE_L(&v[4], &v[4], factor);
    lift = (float)rand() * 4.656612873077393e-10f * 0.1f + 0.1f;
    v[5] -= lift;
    obj->rot[2] = angle;
    obj->scale[0] = size;
    obj->scale[1] = size;
    obj->scale[2] = size;
    obj->pos[3] = 0;
    obj->vel[3] = 0;
    obj->rot[0] = 0;
    obj->rot[1] = 0;
    obj->rot[3] = 0;
    obj->scale[3] = 0;
    obj->scale_vel[3] = 0;
    obj->pos[0] = v[0];
    obj->pos[1] = v[1];
    obj->pos[2] = v[2];
    obj->vel[0] = v[4];
    obj->vel[1] = v[5];
    obj->vel[2] = v[6];
    obj->scale_vel[0] = 0.008f;
    obj->scale_vel[1] = 0.008f;
    obj->scale_vel[2] = 0.008f;
    rcefObjAnimeStart(&g_RcefMainCtx, obj, 0);
    rcefTaskSetSeq(&obj->task, SHARED_S1);
    rcefTaskWait(&obj->task, 20);
}
