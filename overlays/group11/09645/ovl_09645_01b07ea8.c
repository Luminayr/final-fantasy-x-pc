/* Effect 09645 (short form of the summoning of Anima): cleanup that frees the extra model 0x300F and the camera and
 * gives caster and target back to the battle. Nothing in the overlay calls it. */
#include "anima_summon.h"
#include "ovl_resident.h"

extern int g_caster_id;
extern struct Chr *g_anima_chr;
extern struct Chr *g_caster_chr;
extern struct Chr *g_target_chr;
extern EgoCamMat g_camera_mat;

int ChN_DataDispose(s32, s32);
void ChN_DisposeSystemMGRP(s32, s32);
void Sg_AccSetClear(s32, s32, s32, s32);
void MsEffectSetMotionFlag(s32);

s32 unused_anima_summon_cleanup(void)
{
    Sg_AccSetClear(0, 0, 0, 0);
    Ch_Dispose(g_anima_chr);
    ChN_DataDispose(0x300F, 0);
    ChN_DisposeSystemMGRP(0x300F, 1);
    Ch_SetOrgMatrix(g_caster_chr, 0);
    Ch_SetOrgMatrix(g_target_chr, 0);
    ego_cam_mat_free(&g_camera_mat);
    MsEffectSetMotionFlag(g_caster_id);
    MsEffectEndMotion(g_caster_id, 0);
    return 0;
}
