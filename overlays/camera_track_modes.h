#ifndef FFX_CAMERA_TRACK_MODES_H
#define FFX_CAMERA_TRACK_MODES_H

/* What a track of the effect camera does with its point: CameraTrack.mode and EffectTrack.type. */
enum CameraTrackMode {
    CAMERA_TRACK_STILL = 0,
    CAMERA_TRACK_LERP = 1,
    CAMERA_TRACK_VELOCITY = 2,
    CAMERA_TRACK_TABLE = 3,
    CAMERA_TRACK_TABLE_EASED = 4,
    CAMERA_TRACK_ORBIT = 5,
    CAMERA_TRACK_ORBIT_EASED = 6
};

/* The same for the roll angle (CameraRoll.mode) and the depth of the projection plane (CameraDepth.mode). */
enum CameraRollMode {
    CAMERA_ROLL_STILL = 0,
    CAMERA_ROLL_LERP = 1,
    CAMERA_ROLL_TABLE = 2
};

enum CameraDepthMode {
    CAMERA_DEPTH_STILL = 0,
    CAMERA_DEPTH_STEP = 1,      /* a fixed step every frame */
    CAMERA_DEPTH_TABLE = 2,
    CAMERA_DEPTH_TABLE_EASED = 3
};

#endif
