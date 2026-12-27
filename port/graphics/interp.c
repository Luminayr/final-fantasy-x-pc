/* Camera and character transform history for high-refresh sub-frame interpolation.
 * Game logic remains 100% deterministic at 50/60 Hz; this module only records
 * read-only transform snapshots per logic frame and derives motion + cut flags. */
#include "interp.h"
#include <math.h>
#include <string.h>

enum { CHAR_SLOTS = 512 };

typedef struct CharSlot {
    uintptr_t key;
    unsigned int lastFrame;
    int valid, cut;
    float prevScreen[4][4], currScreen[4][4];
    float prevClip[4][4], currClip[4][4];
} CharSlot;

static float s_PrevCam[4][4], s_CurrCam[4][4];
static unsigned int s_LastCamFrame;
static int s_CamValid, s_CamCut;
static float s_CamFlowX, s_CamFlowY;

static CharSlot s_Chars[CHAR_SLOTS];
static unsigned int s_LastCharFrame;
static float s_CharFlowSumX, s_CharFlowSumY;
static int s_CharFlowCount;

static float clampf(float x, float lo, float hi)
{
    return x < lo ? lo : x > hi ? hi : x;
}

static void matDiff(const float a[4][4], const float b[4][4], float *rotDiff, float *transDiff)
{
    float rd = 0.0f, td = 0.0f;

    for (int c = 0; c < 3; c++) {
        for (int r = 0; r < 3; r++) {
            float d = b[c][r] - a[c][r];
            rd += d * d;
        }
    }
    for (int r = 0; r < 3; r++) {
        float d = b[3][r] - a[3][r];
        td += d * d;
    }
    *rotDiff = rd;
    *transDiff = td;
}

static void lerpMat(float out[4][4], const float a[4][4], const float b[4][4], float alpha)
{
    for (int c = 0; c < 4; c++) {
        for (int r = 0; r < 4; r++) {
            out[c][r] = a[c][r] + (b[c][r] - a[c][r]) * alpha;
        }
    }
}

void ffxInterpReset(void)
{
    s_CamValid = 0;
    s_CamCut = 1;
    s_CamFlowX = s_CamFlowY = 0.0f;
    s_LastCamFrame = 0;
    memset(s_Chars, 0, sizeof(s_Chars));
    s_LastCharFrame = 0;
    s_CharFlowSumX = s_CharFlowSumY = 0.0f;
    s_CharFlowCount = 0;
}

void ffxInterpRecordCamera(const float cam[4][4], unsigned int frame)
{
    if (!s_CamValid) {
        memcpy(s_PrevCam, cam, sizeof(s_PrevCam));
        memcpy(s_CurrCam, cam, sizeof(s_CurrCam));
        s_LastCamFrame = frame;
        s_CamValid = 1;
        s_CamCut = 1;
        s_CamFlowX = s_CamFlowY = 0.0f;
        return;
    }
    if (frame == s_LastCamFrame) {
        return;
    }
    float rotDiff = 0.0f, transDiff = 0.0f;
    matDiff(s_CurrCam, cam, &rotDiff, &transDiff);
    if ((frame - s_LastCamFrame) > 4u || rotDiff > 0.15f || transDiff > 1600.0f) {
        memcpy(s_PrevCam, cam, sizeof(s_PrevCam));
        memcpy(s_CurrCam, cam, sizeof(s_CurrCam));
        s_CamCut = 1;
        s_CamFlowX = s_CamFlowY = 0.0f;
    } else {
        memcpy(s_PrevCam, s_CurrCam, sizeof(s_PrevCam));
        memcpy(s_CurrCam, cam, sizeof(s_CurrCam));
        s_CamCut = 0;
        /* Approximate 2D screen-space UV shift from camera view-space translation & rotation delta. */
        float dRotX = (s_CurrCam[2][0] - s_PrevCam[2][0]);
        float dRotY = (s_CurrCam[2][1] - s_PrevCam[2][1]);
        float dTx = (s_CurrCam[3][0] - s_PrevCam[3][0]) * 0.0005f;
        float dTy = (s_CurrCam[3][1] - s_PrevCam[3][1]) * 0.0005f;
        s_CamFlowX = clampf((dRotX * 0.65f + dTx), -0.06f, 0.06f);
        s_CamFlowY = clampf((dRotY * 0.65f + dTy), -0.06f, 0.06f);
    }
    s_LastCamFrame = frame;
}

void ffxInterpRecordCharacter(uintptr_t key, const float screen[4][4], const float clip[4][4], unsigned int frame)
{
    if (frame != s_LastCharFrame) {
        s_LastCharFrame = frame;
        s_CharFlowSumX = s_CharFlowSumY = 0.0f;
        s_CharFlowCount = 0;
    }
    unsigned int idx = (unsigned int)((key >> 4) ^ (key >> 13)) % CHAR_SLOTS;
    CharSlot *slot = &s_Chars[idx];

    if (!slot->valid || slot->key != key || (frame - slot->lastFrame) > 4u) {
        slot->key = key;
        slot->lastFrame = frame;
        slot->valid = 1;
        slot->cut = 1;
        memcpy(slot->prevScreen, screen, sizeof(slot->prevScreen));
        memcpy(slot->currScreen, screen, sizeof(slot->currScreen));
        memcpy(slot->prevClip, clip, sizeof(slot->prevClip));
        memcpy(slot->currClip, clip, sizeof(slot->currClip));
        return;
    }
    if (slot->lastFrame == frame) {
        return;
    }
    float rotDiff = 0.0f, transDiff = 0.0f;
    matDiff(slot->currScreen, screen, &rotDiff, &transDiff);
    if (rotDiff > 0.25f || transDiff > 2500.0f) {
        memcpy(slot->prevScreen, screen, sizeof(slot->prevScreen));
        memcpy(slot->currScreen, screen, sizeof(slot->currScreen));
        memcpy(slot->prevClip, clip, sizeof(slot->prevClip));
        memcpy(slot->currClip, clip, sizeof(slot->currClip));
        slot->cut = 1;
    } else {
        memcpy(slot->prevScreen, slot->currScreen, sizeof(slot->prevScreen));
        memcpy(slot->currScreen, screen, sizeof(slot->currScreen));
        memcpy(slot->prevClip, slot->currClip, sizeof(slot->prevClip));
        memcpy(slot->currClip, clip, sizeof(slot->currClip));
        slot->cut = 0;
        /* Screen-space NDC/UV translation delta from character root transform. */
        float pw = fabsf(slot->prevScreen[3][3]) > 1e-4f ? slot->prevScreen[3][3] : 1.0f;
        float cw = fabsf(slot->currScreen[3][3]) > 1e-4f ? slot->currScreen[3][3] : 1.0f;
        float dx = (slot->currScreen[3][0] / cw - slot->prevScreen[3][0] / pw) * (1.0f / 512.0f);
        float dy = (slot->currScreen[3][1] / cw - slot->prevScreen[3][1] / pw) * (1.0f / 416.0f);
        if (fabsf(dx) < 0.08f && fabsf(dy) < 0.08f) {
            s_CharFlowSumX += dx;
            s_CharFlowSumY += dy;
            s_CharFlowCount++;
        }
    }
    slot->lastFrame = frame;
}

int ffxInterpGetCamera(float out[4][4], float alpha)
{
    if (!s_CamValid) {
        return 0;
    }
    if (s_CamCut || alpha >= 1.0f) {
        memcpy(out, s_CurrCam, sizeof(s_CurrCam));
        return 1;
    }
    lerpMat(out, s_PrevCam, s_CurrCam, clampf(alpha, 0.0f, 1.0f));
    return 1;
}

int ffxInterpGetCharacter(uintptr_t key, float outScreen[4][4], float outClip[4][4], float alpha)
{
    unsigned int idx = (unsigned int)((key >> 4) ^ (key >> 13)) % CHAR_SLOTS;
    const CharSlot *slot = &s_Chars[idx];

    if (!slot->valid || slot->key != key) {
        return 0;
    }
    if (slot->cut || alpha >= 1.0f) {
        memcpy(outScreen, slot->currScreen, sizeof(slot->currScreen));
        memcpy(outClip, slot->currClip, sizeof(slot->currClip));
        return 1;
    }
    float a = clampf(alpha, 0.0f, 1.0f);
    lerpMat(outScreen, slot->prevScreen, slot->currScreen, a);
    lerpMat(outClip, slot->prevClip, slot->currClip, a);
    return 1;
}

void ffxInterpFrameMotion(float *flowX, float *flowY, int *cut)
{
    if (s_CamValid && s_CamCut) {
        *flowX = 0.0f;
        *flowY = 0.0f;
        *cut = 1;
        return;
    }
    *cut = 0;
    if (s_CamValid && (fabsf(s_CamFlowX) > 1e-5f || fabsf(s_CamFlowY) > 1e-5f)) {
        *flowX = s_CamFlowX;
        *flowY = s_CamFlowY;
    } else if (s_CharFlowCount > 0) {
        *flowX = clampf(s_CharFlowSumX / (float)s_CharFlowCount, -0.05f, 0.05f);
        *flowY = clampf(s_CharFlowSumY / (float)s_CharFlowCount, -0.05f, 0.05f);
    } else {
        *flowX = 0.0f;
        *flowY = 0.0f;
    }
}
