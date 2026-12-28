/* Free-flight camera (F8 toggle) for field and battle exploration.
 * World convention: Y is down, pitch > 0 looks up, 10.0 units ~= 1 meter.
 * When enabled, captures the active game camera pose on the first frame so there
 * is no jump, then lets the player fly freely while suppressing character distance culling. */
#include "ffx_features.h"
#include "platform.h"
#include <math.h>
#include <stdio.h>

volatile int ffxFreeCamOn;
volatile int ffxPerfmonOn;

static float s_Eye[3];
static float s_Yaw;
static float s_Pitch;
static int s_Init;
static int s_SpeedIdx = 1; /* 0: slow, 1: normal, 2: fast, 3: turbo */

static const float s_Speeds[4] = { 0.6f, 1.8f, 5.0f, 14.0f };
static const char *const s_SpeedNames[4] = { "0.3x", "1x", "3x", "8x" };

void ffxFreeCamToggle(void)
{
    ffxFreeCamOn = !ffxFreeCamOn;
    s_Init = 0;
    if (ffxFreeCamOn) {
        ffxHudToast("FREE CAM: ON (WASD/QE/ARROWS)");
        ffxLog("freecam: enabled");
    } else {
        ffxHudToast("FREE CAM: OFF");
        ffxLog("freecam: disabled");
    }
}

void ffxFreeCamDrive(float forward, float right, float up, float yawDelta, float pitchDelta, int speedStep)
{
    float cy, sy, cp, sp, spd;
    float rx, rz, fx, fy, fz;

    if (!ffxFreeCamOn) {
        return;
    }
    if (speedStep != 0) {
        int next = s_SpeedIdx + speedStep;
        if (next < 0) next = 0;
        if (next > 3) next = 3;
        if (next != s_SpeedIdx) {
            char msg[64];
            s_SpeedIdx = next;
            snprintf(msg, sizeof(msg), "FREE CAM SPEED: %s", s_SpeedNames[s_SpeedIdx]);
            ffxHudToast(msg);
        }
    }
    if (!s_Init) {
        return;
    }
    s_Yaw += yawDelta;
    s_Pitch += pitchDelta;
    if (s_Pitch > 1.50f) s_Pitch = 1.50f;
    if (s_Pitch < -1.50f) s_Pitch = -1.50f;

    cy = cosf(s_Yaw);
    sy = sinf(s_Yaw);
    cp = cosf(s_Pitch);
    sp = sinf(s_Pitch);
    spd = s_Speeds[s_SpeedIdx];

    /* Right = (cy, 0, -sy), Forward = (sy*cp, -sp, cy*cp), Up = (0, -1, 0) since Y is down */
    rx = cy;
    rz = -sy;
    fx = sy * cp;
    fy = -sp;
    fz = cy * cp;

    s_Eye[0] += (fx * forward + rx * right) * spd;
    s_Eye[1] += (fy * forward - up) * spd;
    s_Eye[2] += (fz * forward + rz * right) * spd;
}

int ffxFreeCamApply(float *m)
{
    float cy, sy, cp, sp;
    float a[3][3];
    int i, k;

    if (!ffxFreeCamOn || !m) {
        return 0;
    }
    if (!s_Init) {
        /* Extract current game camera pose from row-major orthonormal view matrix m:
         * axis[k] = (m[0*4+k], m[1*4+k], m[2*4+k]), t[k] = m[12+k] = -dot(axis[k], eye). */
        float rx = m[0], ry = m[4], rz = m[8];
        float dx = m[1], dy = m[5], dz = m[9];
        float fx = m[2], fy = m[6], fz = m[10];
        float tx = m[12], ty = m[13], tz = m[14];
        float negFy = -fy;

        s_Eye[0] = -(tx * rx + ty * dx + tz * fx);
        s_Eye[1] = -(tx * ry + ty * dy + tz * fy);
        s_Eye[2] = -(tx * rz + ty * dz + tz * fz);
        if (negFy > 1.0f) negFy = 1.0f;
        if (negFy < -1.0f) negFy = -1.0f;
        s_Yaw = atan2f(fx, fz);
        s_Pitch = asinf(negFy);
        s_Init = 1;
    }

    cy = cosf(s_Yaw);
    sy = sinf(s_Yaw);
    cp = cosf(s_Pitch);
    sp = sinf(s_Pitch);

    /* Right, Down, Forward */
    a[0][0] = cy;       a[0][1] = 0.0f; a[0][2] = -sy;
    a[1][0] = sy * sp;  a[1][1] = cp;   a[1][2] = cy * sp;
    a[2][0] = sy * cp;  a[2][1] = -sp;  a[2][2] = cy * cp;

    for (i = 0; i < 3; i++) {
        for (k = 0; k < 3; k++) {
            m[i * 4 + k] = a[k][i];
        }
        m[i * 4 + 3] = 0.0f;
    }
    for (k = 0; k < 3; k++) {
        m[12 + k] = -(a[k][0] * s_Eye[0] + a[k][1] * s_Eye[1] + a[k][2] * s_Eye[2]);
    }
    m[15] = 1.0f;
    return 1;
}

int ffxFreeCamPos(float *xyz)
{
    if (!ffxFreeCamOn || !s_Init || !xyz) {
        return 0;
    }
    xyz[0] = s_Eye[0];
    xyz[1] = s_Eye[1];
    xyz[2] = s_Eye[2];
    return 1;
}
