#ifndef FFX_RT_BACKEND_H
#define FFX_RT_BACKEND_H

#include "scene3d.h"
#include <stdint.h>

/* Cross-platform Hardware Ray Tracing Backend Interface.
 * - macOS Apple Silicon: Metal Ray Tracing (MTLAccelerationStructure + ray_query) in port/sdl/rt_metal.m
 * - Linux / Windows: Vulkan VK_KHR_ray_query / DXR interface (fallback stub in port/sdl/rt_stub.c) */

enum {
    RT_MODE_OFF         = 0,
    RT_MODE_SHADOWS     = 1,
    RT_MODE_REFLECTIONS = 2,
    RT_MODE_FULL        = 3,
    RT_MODE_COUNT       = 4,
};

typedef enum RtBackendKind {
    RT_BACKEND_NONE      = 0,
    RT_BACKEND_METAL     = 1,
    RT_BACKEND_VULKAN_RQ = 2,
    RT_BACKEND_DXR       = 3,
} RtBackendKind;

typedef struct RtStats {
    unsigned long long frames;
    unsigned long long totalTris;
    unsigned long long totalRays;
    double lastMs;
} RtStats;

int rtInit(void);
void rtShutdown(void);
int rtIsSupported(void);
RtBackendKind rtBackendKind(void);
const char *rtBackendName(void);

/* Trace one frame of hardware ray tracing from the captured 3D view-space scene.
 * Outputs:
 *   outShadowRgba: width*height*4 RGBA8 where RGB = shadow*AO multiplier (255 = fully lit), A = hit mask (255 = hit)
 *   outReflRgba:   width*height*4 RGBA8 where RGB = ray-traced reflection color, A = reflection blend weight (0..255)
 * Returns 1 if valid RT buffers were produced, 0 otherwise. */
int rtTraceFrame(const Scene3dFrame *scene, int width, int height,
                 float ofx, float ofy, float dispW, float dispH, int mode,
                 uint8_t *outShadowRgba, uint8_t *outReflRgba);

void rtGetStats(RtStats *out);

#endif
