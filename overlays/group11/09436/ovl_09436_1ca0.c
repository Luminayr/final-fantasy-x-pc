/* Effect 09436 (Energy Rain): the sixteen beams. Each one flies along a cubic curve and draws its trail. At its end
 * it starts a hit of random size, and the trail stays there for a few frames more. */
#include "common.h"
#include "vector_ops.h"

#include "ovl_resident.h"
#include "scene.h"

void energy_rain_beams_task(P8Task *task) {
    float mat[16];
    float position[4];
    EnergyRainWork *work = g_scene_work;
    EnergyRainBeam *beam;
    s32 i;

    sceVu0UnitMatrix(mat);
    mtx_scale_xyz(mat, 0.06f);

    beam = work->beams;
    for (i = 0; i < 16; beam++, i++) {
        if (beam->remaining > 0) {
            float t;
            s32 j;

            beam->remaining--;
            t = (float)beam->remaining / (float)beam->duration;
            for (j = 0; j < 3; j++) {
                position[j] = bezier_eval_cubic(beam->points[3][j], beam->points[2][j], beam->points[1][j], beam->points[0][j], t);
            }
            animated_trail_draw(&beam->trail, mat, position);
            if (beam->remaining == 0) {
                P8PObj *hit = &beam->hit;
                particle_mgr_start(&g_particle_mgr, hit, ENERGY_RAIN_PARTICLE_BEAM_HIT,
                                   (op_random(0.5f) + 1.0f) * 0.3f, 0, 0, 0);
                hit->rot.f[1] = work->returnRotation.f[1];
                copy_vec(&beam->hit.trans, beam->points[3]);
                hit->trans.f[1] -= 0.5f;
            }
        } else if (beam->trail.steps > 0) {
            beam->trail.steps /= 2;
            animated_trail_draw(&beam->trail, mat, beam->points[3]);
        }
    }
}
