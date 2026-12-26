#ifndef FFX_DRAW_MODEL_PARTICLES_H
#define FFX_DRAW_MODEL_PARTICLES_H

#include "model_particle_mesh.h"

extern u8 g_particle_mgr[];
extern MESH_SCENE *g_scene_work;
extern void hellfire_draw_state_init(void);
extern MeshModelEntry *particle_mgr_get_resource(void *, s32);
extern void sceVu0UnitMatrix(float *);
extern void mtx_rot_zxy(float *, float *);
extern void sceVu0MulMatrix(float *, float *, float *);
extern void sceVu0ApplyMatrix(float *, float *, float *);
extern void sceVu0ScaleVectorXYZ(float *, float *, float);
extern void mtx_scale_xyz(float *, float);
extern void MESH_DRAW(MeshModel *, float *);

#endif
