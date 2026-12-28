/* Cross-platform Hardware Ray Tracing stub for non-Apple platforms
 * (interface ready for Vulkan VK_KHR_ray_query on Linux and DXR on Windows). */
#include "../graphics/rt_backend.h"
#include <string.h>

int rtInit(void) { return 0; }
void rtShutdown(void) {}
int rtIsSupported(void) { return 0; }
RtBackendKind rtBackendKind(void) { return RT_BACKEND_NONE; }
const char *rtBackendName(void) { return "none (Vulkan VK_KHR_ray_query / DXR stub)"; }

int rtTraceFrame(const Scene3dFrame *scene, int width, int height,
                 float ofx, float ofy, float dispW, float dispH, int mode,
                 uint8_t *outShadowRgba, float *outReflRgba32f)
{
    (void)scene; (void)width; (void)height; (void)ofx; (void)ofy;
    (void)dispW; (void)dispH; (void)mode; (void)outShadowRgba; (void)outReflRgba32f;
    return 0;
}

void rtGetStats(RtStats *out)
{
    if (out) {
        memset(out, 0, sizeof(*out));
    }
}
