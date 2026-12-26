/* Fire Breath: one ember. It starts at a particle of the stream and flies on with a tenth of its speed. The includer
 * defines SHARED_FN, SHARED_S1 and VEC3_COPY, and declares RcefObj, W3Task, VEC3_SCALE and what else is used here. */
void SHARED_FN(RcefObj *obj)
{
    RcefObj *source = (RcefObj *)obj->task.frame[obj->task.sp].count;
    float v[8];
    float angle;
    float size;
    float factor;

    angle = (float)rand() * 4.656612873077393e-10f * 360.0f;
    size = (float)rand() * 4.656612873077393e-10f * 0.15f + 0.25f;
    obj->flagsBC |= 0x4000;
    VEC3_COPY(v, source->pos);
    VEC3_COPY(&v[4], source->vel);
    factor = 0.1f;
    VEC3_SCALE(&v[4], &v[4], factor);
    obj->rot[2] = angle;
    obj->pos[3] = 0;
    obj->vel[3] = 0;
    obj->rot[0] = 0;
    obj->rot[1] = 0;
    obj->rot[3] = 0;
    obj->pos[0] = v[0];
    obj->pos[1] = v[1];
    obj->pos[2] = v[2];
    obj->vel[0] = v[4];
    obj->vel[1] = v[5];
    obj->vel[2] = v[6];
    obj->scale[0] = size;
    obj->scale[1] = size;
    obj->scale[3] = 0;
    obj->scale[2] = size;
    obj->rgba[0] = 1.42f;
    obj->rgba[1] = 1.11f;
    obj->rgba[2] = 0.8f;
    obj->rgba[3] = 1.0f;
    rcefObjAnimeStart(&g_RcefMainCtx, obj, 1);
    rcefTaskSetSeq(&obj->task, SHARED_S1);
    rcefTaskWait(&obj->task, 10);
}
