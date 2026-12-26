#include "light_mgr.h"
#include "p8_types.h"
#include "p8_math.h"

#include "ovl_resident.h"

extern void Sg_LightSetDir(int, void *);
extern void Sg_LightSetColor(int, void *);
extern void effect_task_free(P8Task *);
extern float angle_unwrap_signed(float, float);

void effect_light_mgr_restore(LightMgr *mgr)
{
    int i;

    for (i = 0; i < 3; i++) {
        Sg_LightSetDir(i, mgr->orig_dir[i]);
        Sg_LightSetColor(i, mgr->orig_col[i]);
    }
    Sg_LightSetColor(i, mgr->orig_col[i]);
    if (mgr->task != 0) {
        effect_task_free(mgr->task);
        mgr->task = 0;
    }
}

void effect_light_mgr_set_dir(LightMgr *mgr, int idx, float *target, int duration)
{
    LightSlot *s = &mgr->dir[idx];

    copy_vec(s->start, s->cur);
    copy_vec(s->end, target);
    s->duration = duration;
    s->timer = duration;
}

void effect_light_mgr_set_color(LightMgr *mgr, int idx, float *target, int duration)
{
    LightSlot *s = &mgr->col[idx];

    copy_vec(s->start, s->cur);
    copy_vec(s->end, target);
    s->duration = duration;
    s->timer = duration;
}

void effect_light_mgr_task(P8Task *task)
{
    float identity[16];
    float rot[16];
    float base[4];
    float out[4];
    LightMgr *mgr = task->arg.work;
    LightSlot *dir = mgr->dir;
    LightSlot *color = mgr->col;
    int i;
    int j;
    float t;

    base[0] = 0.0f;
    base[1] = 0.0f;
    base[2] = 1.0f;
    base[3] = 1.0f;
    sceVu0UnitMatrix(identity);

    for (i = 0; i < 3; i++) {
        if (dir->timer > 0) {
            dir->timer--;
        }
        t = (float)dir->timer / (float)dir->duration;
        for (j = 0; j < 2; j++) {
            dir->cur[j] = lerp_ang(angle_unwrap_signed(dir->start[j], dir->end[j]), dir->start[j], t);
        }
        sceVu0RotMatrixX(rot, identity, dir->cur[0]);
        sceVu0RotMatrixY(rot, rot, dir->cur[1]);
        dir++;
        sceVu0ApplyMatrix(out, rot, base);
        Sg_LightSetDir(i, out);

        if (color->timer > 0) {
            color->timer--;
        }
        t = (float)color->timer / (float)color->duration;
        for (j = 0; j < 3; j++) {
            color->cur[j] = color->end[j] * (1.0f - t) + color->start[j] * t;
        }
        color->cur[3] = 1.0f;
        Sg_LightSetColor(i, color->cur);
        color++;
    }

    {
        if (color->timer > 0) {
            color->timer--;
        }
        t = (float)color->timer / (float)color->duration;
        for (j = 0; j < 3; j++) {
            color->cur[j] = color->end[j] * (1.0f - t) + color->start[j] * t;
        }
        color->cur[3] = 1.0f;
        Sg_LightSetColor(i, color->cur);
    }
}
