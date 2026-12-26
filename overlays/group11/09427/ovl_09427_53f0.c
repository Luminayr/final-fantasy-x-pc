/* The same in 80 overlays (units.json lists them), here for 09427 (ice cracks on Lake Macalania): one of the two
 * vector tracks of an effect camera, and one step of a track in the way its type says. */
#include "effect_camera.h"
#include "camera_track_modes.h"

extern void effect_camera_track_step_lerp(EffectTrack *, EffectVec *);
extern void effect_camera_track_step_vel(EffectTrack *, EffectVec *);
extern void effect_camera_track_step_table(EffectTrack *, EffectVec *);
extern void effect_camera_track_step_table_eased(EffectTrack *, EffectVec *);
extern void effect_camera_track_step_orbit(EffectTrack *, EffectVec *);
extern void effect_camera_track_step_orbit_eased(EffectTrack *, EffectVec *);

EffectTrack *effect_camera_get_track(EffectCamera *camera, int sel)
{
    return sel == 0 ? &camera->track[0] : &camera->track[1];
}

void effect_camera_track_step(EffectTrack *track, EffectVec *out)
{
    switch (track->type) {
    case CAMERA_TRACK_STILL:
        break;
    case CAMERA_TRACK_LERP:
        effect_camera_track_step_lerp(track, out);
        break;
    case CAMERA_TRACK_VELOCITY:
        effect_camera_track_step_vel(track, out);
        break;
    case CAMERA_TRACK_TABLE:
        effect_camera_track_step_table(track, out);
        break;
    case CAMERA_TRACK_TABLE_EASED:
        effect_camera_track_step_table_eased(track, out);
        break;
    case CAMERA_TRACK_ORBIT:
        effect_camera_track_step_orbit(track, out);
        break;
    case CAMERA_TRACK_ORBIT_EASED:
        effect_camera_track_step_orbit_eased(track, out);
        break;
    }
}
