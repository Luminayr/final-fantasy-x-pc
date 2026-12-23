#include "particle_step.h"
#include "particle_runtime.h"

#include "ovl_resident.h"
#include "ovl_globals.h"
extern int D_01B00458;
extern HeapCfg *D_01B00474;
extern HeapMgr D_01B00478;
extern Slot80 D_01B00530;
extern float D_01B00BD0[4];
extern char D_01B02B38[];


extern int func_01B01EB0(char *, ...);

int sahagin_eaten_pole_init(void)
{
    func_01B01EB0(D_01B02B38, D_01B00458);
    g_PppCurrentHeapMgr = &D_01B00478;
    _pppStartPart(&D_01B00530, 0x1000, PARTICLE_PART(D_01B00474->parts, 0), 1);
    {
        float f1;
        float f0;
        float f3;

        float f2;

        float f4;
        float *bd0;
        int one;
        int ret;

        f1 = 1.0f;

        bd0 = D_01B00BD0;
        f0 = 0.3125f;


        f3 = -154.371979f;
        one = 1;

        bd0[3] = f1;
        ret = 1;
        f2 = 16.6666718f;

        D_01B00530.pose.position.z = f3;
        D_01B00530.pose.scale[2] = f0;
        f4 = -40.2568626f;

        D_01B00BD0[0] = f2;
        D_01B00530.pose.position.x = f2;
        D_01B00530.pose.position.y = f4;
        D_01B00530.pose.position.w = f1;
        D_01B00530.pose.scale[0] = f0;

        D_01B00530.pose.scale[1] = f0;
        D_01B00530.pose.scale[3] = f1;
        D_01B00530.pose.angles[3] = one;
        D_01B00530.pose.angles[1] = 0;
        D_01B00530.pose.angles[2] = 0;
        D_01B00530.pose.angles[0] = 0;
        bd0[2] = f3;
        bd0[1] = f4;
        return ret;
    }
}

int sahagin_eaten_pole_update(void)
{
    g_PppCurrentHeapMgr = &D_01B00478;
    MsCopyScreenMatrix(&g_pppScreenMatrix);
    MsCopyCameraMatrix(&g_pppCameraMatrix);
    pppSetMatrix(&D_01B00530);
    sceVu0MulMatrix(&g_pppWorldViewMatrix, &g_pppCameraMatrix, &g_pppWorldMatrix);
    sceVu0MulMatrix(&g_pppWorldScreenMatrix, &g_pppScreenMatrix, &g_pppWorldViewMatrix);
    g_PppCurrentHeapMgr = &D_01B00478;
    _pppRunPart(&D_01B00530, PARTICLE_STEP_CALLBACKS);
    return 1;
}
