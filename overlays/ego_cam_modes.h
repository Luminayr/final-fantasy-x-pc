#ifndef FFX_EGO_CAM_MODES_H
#define FFX_EGO_CAM_MODES_H

/* EgoCam.eyeMode */
enum { EGO_CAM_EYE_DAMPED = 0, EGO_CAM_EYE_LINEAR = 1 };

/* EgoCam.angleMode: angleRate is a factor, or it is subtracted every frame */
enum { EGO_CAM_ANGLE_FACTOR = 0, EGO_CAM_ANGLE_STEP = 1 };

#endif
