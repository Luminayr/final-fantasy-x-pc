/* Hellfire: turns the caster to the middle of the map. The includer declares Vec4Q. */
#include "p8_math.h"

void hellfire_face_map_center(void)
{
    Vec4Q v0;
    Vec4Q v1;
    Vec4Q v2;

    effect_target_get_pos(-1, &v0, 0);
    effect_get_map_center(&v1);
    vec3_dir_to_pitch_yaw(&v2, &v0, &v1);
    v2.f[1] = wrapped_angle(-v2.f[1] + HALF_PI);
    MsSetChrTargetDir(effect_target_get_chr_id(-1), 1, v2.f[1]);
}
