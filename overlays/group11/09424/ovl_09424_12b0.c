/* Effect 09424 (Desperado): the muzzle of the gun, half a unit along bone 6 of the caster (its offsets count in
 * thousandths), and a particle that is tied to it. With each impact the blur starts again at 80 and is gone after 16
 * frames, and the screen shakes for 10. */
#include "p8_types.h"
#include "blur_track.h"
#include "ovl_vec.h"
#include "particle_shake.h"
#include "ovl_resident.h"
#include "p8_api.h"
extern BlurTrack g_screen_blur;
extern ParticleShake g_screen_shake;

void desperado_get_muzzle_pos(float *out);
void desperado_get_muzzle_mtx(float (*out)[4]);

void desperado_muzzle_attach_cb(P8PObj *muzzle)
{
    desperado_get_muzzle_mtx(muzzle->basis.matrix);
    desperado_get_muzzle_pos(muzzle->trans.f);
    muzzle->mode = 2;
}

void desperado_blur_shake_start(P8PObj *particle)
{
    g_screen_blur.start = 80;
    g_screen_blur.end = 0;
    g_screen_blur.duration = 16;
    g_screen_blur.remaining = 16;
    g_screen_shake.increment = 0.1f;
    g_screen_shake.phase = 0;
    g_screen_shake.remaining = 10;
}

void *desperado_get_actor_handle(void)
{
    return MsGetChrHandle(20);
}

void desperado_get_muzzle_pos(float *out)
{
    Vec4 offset;

    offset.x = 500.0f;
    offset.y = 0.0f;
    offset.z = 0.0f;
    offset.w = 1.0f;
    effect_target_get_bone_pos(-1, 6, &offset, out);
}

void desperado_get_muzzle_mtx(float (*out)[4])
{
    float turn[16];
    float bone_mtx[16];

    effect_target_get_bone_mtx_unscaled(-1, 6, bone_mtx);
    sceVu0UnitMatrix(turn);
    sceVu0RotMatrixY(turn, turn, -1.5707964f);
    sceVu0MulMatrix(out, bone_mtx, turn);
}
