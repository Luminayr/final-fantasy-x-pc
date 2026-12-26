#include "particle_step.h"
#include "particle_runtime.h"
#include "ovl_resident.h"
#include "ovl_globals.h"
#include "p8_api.h"
#include "timed_effect.h"
extern float g_billboard_mtx[16];
extern TtRing g_tt_scene;
extern HeapMgr g_particle_heap_mgr;
extern HeapCfg *g_particle_cfg;

int title_part0_update(Slot80 *part) {
    float camera[16], inverseCamera[16], unused[16], scale[16];
    float position[4];
    MsCopyCameraMatrix(camera);
    sceVu0InversMatrix(inverseCamera, camera);
    sceVu0CopyMatrix(g_billboard_mtx, inverseCamera);
    sceVu0ApplyMatrix(position, inverseCamera, &part->pose.position.x);
    sceVu0CopyVector(&g_billboard_mtx[12], position);
    mtx_make_scale_uniform(scale, part->pose.scale[0]);
    sceVu0MulMatrix(g_billboard_mtx, g_billboard_mtx, scale);
    sceVu0CopyMatrix(g_pppWorldMatrix, g_billboard_mtx);
    sceVu0MulMatrix(g_pppWorldViewMatrix, g_pppCameraMatrix, g_pppWorldMatrix);
    sceVu0MulMatrix(g_pppWorldScreenMatrix, g_pppScreenMatrix, g_pppWorldViewMatrix);
    if (g_tt_scene.frame >= 801) {
        g_pppUpdatePaused = 1;
    }
    { HeapMgr *heap = &g_particle_heap_mgr;
    g_PppCurrentHeapMgr = heap;
    if (_pppRunPart(part, PARTICLE_STEP_CALLBACKS)) {
        g_PppCurrentHeapMgr = heap;
        _pppAllFreePObject(part);
        g_PppCurrentHeapMgr = heap;
        _pppStartPart(part, 0x1000, PARTICLE_PART(g_particle_cfg->parts, 0), 1);
    }
    } return 1;
}
