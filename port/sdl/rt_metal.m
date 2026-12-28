/* Apple Silicon Hardware Ray Tracing backend v2 using Metal Ray Tracing:
 * - Real 3D BVH (MTLAccelerationStructure BLAS/TLAS + metal::raytracing::intersector)
 * - 1-Bounce Hardware RT Global Illumination (colored bounce light + sky fill + contact AO)
 * - Warm/Cool Soft Sun Shadows (6-sample Vogel disk penumbra using FFX scene light)
 * - Hybrid Full-Textured Hardware RT Reflections (3D ray hit -> screen-space textured sample + 3D BVH fallback) */
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "../graphics/rt_backend.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct RtUniforms {
    float proj[16];
    float invProj[16];
    float lightDir[4];   /* xyz = normalized direction toward light, w = mode */
    float lightColor[4]; /* rgb = light tint, w = triCount */
    float screen[4];     /* x = ofx, y = ofy, z = dispW, w = dispH */
    uint32_t dims[4];    /* x = width, y = height, z = frameIndex, w = flags */
} RtUniforms;

static const char *s_MetalRtSource =
"#include <metal_stdlib>\n"
"#include <metal_raytracing>\n"
"using namespace metal;\n"
"using namespace metal::raytracing;\n"
"\n"
"struct Scene3dVertAttr {\n"
"    packed_float3 normal;\n"
"    uint matFlags;\n"
"    float4 color;\n"
"};\n"
"\n"
"struct RtUniforms {\n"
"    float4x4 proj;\n"
"    float4x4 invProj;\n"
"    float4 lightDir;\n"
"    float4 lightColor;\n"
"    float4 screen;\n"
"    uint4 dims;\n"
"};\n"
"\n"
"static float hash12(float2 p) {\n"
"    float3 p3 = fract(float3(p.xyx) * 0.1031f);\n"
"    p3 += dot(p3, p3.yzx + 33.33f);\n"
"    return fract((p3.x + p3.y) * p3.z);\n"
"}\n"
"\n"
"static float3 makeTangent(float3 n) {\n"
"    float3 up = fabs(n.y) < 0.9f ? float3(0.0f, 1.0f, 0.0f) : float3(1.0f, 0.0f, 0.0f);\n"
"    return normalize(cross(up, n));\n"
"}\n"
"\n"
"kernel void ffxRaytrace(\n"
"    uint2 gid [[thread_position_in_grid]],\n"
"    constant RtUniforms &u [[buffer(0)]],\n"
"    device const Scene3dVertAttr *attrs [[buffer(1)]],\n"
"    device uchar4 *outShadow [[buffer(2)]],\n"
"    device float4 *outRefl [[buffer(3)]],\n"
"    instance_acceleration_structure tlas [[buffer(4)]])\n"
"{\n"
"    uint w = u.dims.x, h = u.dims.y;\n"
"    if (gid.x >= w || gid.y >= h) return;\n"
"    uint idx = gid.y * w + gid.x;\n"
"\n"
"    float sx = u.screen.x + ((float)gid.x + 0.5f) * (u.screen.z / (float)w);\n"
"    float sy = u.screen.y + ((float)gid.y + 0.5f) * (u.screen.w / (float)h);\n"
"\n"
"    float4 pNear = u.invProj * float4(sx, sy, 100000.0f, 1.0f);\n"
"    float4 pFar  = u.invProj * float4(sx, sy, 1000.0f, 1.0f);\n"
"    if (fabs(pNear.w) < 1e-6f || fabs(pFar.w) < 1e-6f) {\n"
"        outShadow[idx] = uchar4(128, 128, 128, 0);\n"
"        outRefl[idx] = float4(0.0f);\n"
"        return;\n"
"    }\n"
"    float3 oNear = pNear.xyz / pNear.w;\n"
"    float3 oFar  = pFar.xyz / pFar.w;\n"
"    float3 rayDir = normalize(oFar - oNear);\n"
"\n"
"    ray primary;\n"
"    primary.origin = float3(0.0f, 0.0f, 0.0f);\n"
"    primary.direction = rayDir;\n"
"    primary.min_distance = 0.5f;\n"
"    primary.max_distance = 25000.0f;\n"
"\n"
"    intersector<triangle_data, instancing> inter;\n"
"    inter.assume_geometry_type(geometry_type::triangle);\n"
"    inter.force_opacity(forced_opacity::opaque);\n"
"    inter.accept_any_intersection(false);\n"
"\n"
"    auto hit = inter.intersect(primary, tlas);\n"
"    if (hit.type != intersection_type::triangle) {\n"
"        outShadow[idx] = uchar4(128, 128, 128, 0);\n"
"        outRefl[idx] = float4(0.0f);\n"
"        return;\n"
"    }\n"
"\n"
"    uint triId = hit.primitive_id;\n"
"    Scene3dVertAttr attr = attrs[triId];\n"
"    float3 n = normalize(float3(attr.normal));\n"
"    if (dot(n, rayDir) > 0.0f) n = -n;\n"
"    float3 hitPos = primary.origin + rayDir * hit.distance;\n"
"    float3 origin = hitPos + n * max(1.1f, hit.distance * 0.0045f);\n"
"    int mode = (int)u.lightDir.w;\n"
"    bool isChar = (attr.matFlags & 1u) != 0u;\n"
"\n"
"    float3 ldir = normalize(u.lightDir.xyz);\n"
"    float3 lcol = clamp(u.lightColor.rgb, float3(0.55f), float3(1.25f));\n"
"    float rnd = hash12(float2(gid) + float2((float)(u.dims.z & 63u) * 1.73f, 7.19f));\n"
"    float3 t1 = makeTangent(n);\n"
"    float3 t2 = cross(n, t1);\n"
"\n"
"    /* Lighting multiplier starts at neutral 1.0 (encoded as 128 in uchar4) */\n"
"    float3 lighting = float3(1.0f);\n"
"    float4 reflOut = float4(0.0f);\n"
"\n"
"    /* 1. Soft Warm/Cool Hardware RT Shadows (6-sample Vogel disk) */\n"
"    if (mode == 1 || mode == 3) {\n"
"        float ndotl = dot(n, ldir);\n"
"        if (ndotl > 0.05f) {\n"
"            float3 lt1 = makeTangent(ldir);\n"
"            float3 lt2 = cross(ldir, lt1);\n"
"            intersector<triangle_data, instancing> shadowInter;\n"
"            shadowInter.assume_geometry_type(geometry_type::triangle);\n"
"            shadowInter.force_opacity(forced_opacity::opaque);\n"
"            shadowInter.accept_any_intersection(true);\n"
"            float lit = 0.0f;\n"
"            const int SAMPLES = 6;\n"
"            for (int s = 0; s < SAMPLES; s++) {\n"
"                float ang = (rnd + (float)s * 0.381966f) * 6.2831853f;\n"
"                float rad = 0.095f * sqrt(((float)s + 0.5f) / (float)SAMPLES);\n"
"                ray sr;\n"
"                sr.origin = origin;\n"
"                sr.direction = normalize(ldir + lt1 * (cos(ang) * rad) + lt2 * (sin(ang) * rad));\n"
"                sr.min_distance = 0.8f;\n"
"                sr.max_distance = 1400.0f;\n"
"                auto sh = shadowInter.intersect(sr, tlas);\n"
"                if (sh.type != intersection_type::triangle) {\n"
"                    lit += 1.0f;\n"
"                }\n"
"            }\n"
"            lit *= (1.0f / (float)SAMPLES);\n"
"            /* Warm sunlit key boost vs soft cool sky-tinted shadow (never muddy black) */\n"
"            float3 sunTint = mix(float3(1.04f, 1.02f, 0.98f), float3(1.13f, 1.09f, 1.01f), clamp(ndotl, 0.0f, 1.0f)) * mix(float3(1.0f), lcol, 0.30f);\n"
"            float3 shadowTint = isChar ? float3(0.84f, 0.86f, 0.92f) : float3(0.72f, 0.76f, 0.84f);\n"
"            lighting *= mix(shadowTint, sunTint, lit);\n"
"        } else {\n"
"            /* Back-facing to sun: gentle cool sky fill */\n"
"            lighting *= float3(0.90f, 0.93f, 0.98f);\n"
"        }\n"
"    }\n"
"\n"
"    /* 2. 1-Bounce Hardware RT Global Illumination (colored bounce + sky fill + soft crevice AO) */\n"
"    if (mode == 3) {\n"
"        float3 giBounce = float3(0.0f);\n"
"        float closeOcc = 0.0f;\n"
"        const int GI_SAMPLES = 4;\n"
"        for (int s = 0; s < GI_SAMPLES; s++) {\n"
"            float a = (rnd + (float)s * 0.25f) * 6.2831853f;\n"
"            float r = 0.42f + 0.38f * ((float)(s & 1));\n"
"            float z = sqrt(max(0.08f, 1.0f - r * r));\n"
"            float3 dir = normalize(t1 * (cos(a) * r) + t2 * (sin(a) * r) + n * z);\n"
"            ray gr;\n"
"            gr.origin = origin;\n"
"            gr.direction = dir;\n"
"            gr.min_distance = 0.6f;\n"
"            gr.max_distance = 90.0f;\n"
"            auto gh = inter.intersect(gr, tlas);\n"
"            if (gh.type == intersection_type::triangle) {\n"
"                Scene3dVertAttr ga = attrs[gh.primitive_id];\n"
"                float distFade = clamp(1.0f - gh.distance / 90.0f, 0.0f, 1.0f);\n"
"                giBounce += clamp(ga.color.rgb, float3(0.05f), float3(1.0f)) * (0.38f + 0.62f * distFade);\n"
"                if (gh.distance < 16.0f) {\n"
"                    closeOcc += (1.0f - gh.distance / 16.0f);\n"
"                }\n"
"            } else {\n"
"                /* Open sky contributes clean ambient lift */\n"
"                giBounce += float3(0.72f, 0.80f, 0.92f);\n"
"            }\n"
"        }\n"
"        giBounce *= (1.0f / (float)GI_SAMPLES);\n"
"        float ao = mix(1.0f, 0.76f, clamp(closeOcc * (1.0f / (float)GI_SAMPLES), 0.0f, 1.0f));\n"
"        /* Blend colored 1-bounce GI smoothly so crevices stay rich & colorful instead of grey */\n"
"        lighting = lighting * ao * mix(float3(1.0f), float3(0.78f) + giBounce * 0.58f, 0.55f);\n"
"    }\n"
"\n"
"    /* 3. Hybrid Full-Textured Hardware RT Reflections (water, ice, crystal, env-mapped) */\n"
"    if ((mode == 2 || mode == 3) && ((attr.matFlags & 2u) != 0u)) {\n"
"        float3 rdir = reflect(rayDir, n);\n"
"        ray rr;\n"
"        rr.origin = origin;\n"
"        rr.direction = rdir;\n"
"        rr.min_distance = 1.0f;\n"
"        rr.max_distance = 8000.0f;\n"
"        auto rh = inter.intersect(rr, tlas);\n"
"        float ndotv = clamp(dot(n, -rayDir), 0.0f, 1.0f);\n"
"        float fresnel = 0.24f + 0.48f * pow(1.0f - ndotv, 2.5f);\n"
"        if (rh.type == intersection_type::triangle) {\n"
"            float3 rHitPos = rr.origin + rdir * rh.distance;\n"
"            /* Project the true 3D BVH hit point into screen space to sample full-res textured color */\n"
"            float4 clip = u.proj * float4(rHitPos, 1.0f);\n"
"            bool onScreen = false;\n"
"            if (clip.w > 1e-4f) {\n"
"                float2 sp = clip.xy / clip.w;\n"
"                float ru = (sp.x - u.screen.x) / u.screen.z;\n"
"                float rv = (sp.y - u.screen.y) / u.screen.w;\n"
"                if (ru > 0.015f && ru < 0.985f && rv > 0.015f && rv < 0.985f) {\n"
"                    float edgeFade = min(min(ru, 1.0f - ru), min(rv, 1.0f - rv));\n"
"                    float wFade = clamp(edgeFade * 10.0f, 0.0f, 1.0f);\n"
"                    reflOut = float4(ru, rv, -1.0f, fresnel * wFade);\n"
"                    onScreen = true;\n"
"                }\n"
"            }\n"
"            if (!onScreen) {\n"
"                Scene3dVertAttr ra = attrs[rh.primitive_id];\n"
"                float3 rn = normalize(float3(ra.normal));\n"
"                float shade = 0.60f + 0.40f * clamp(fabs(dot(rn, ldir)), 0.0f, 1.0f);\n"
"                float3 rc = clamp(ra.color.rgb * shade, 0.0f, 1.0f);\n"
"                reflOut = float4(rc, fresnel * 0.75f);\n"
"            }\n"
"        } else {\n"
"            float up = clamp(-rdir.y * 0.5f + 0.5f, 0.0f, 1.0f);\n"
"            float3 sky = mix(float3(0.42f, 0.58f, 0.78f), float3(0.16f, 0.34f, 0.64f), up);\n"
"            reflOut = float4(sky, fresnel * 0.30f);\n"
"        }\n"
"    }\n"
"\n"
"    /* Encode lighting [0.0..2.0] into uchar4 [0..255] (128 = 1.0x neutral) */\n"
"    float3 enc = clamp(lighting * 128.0f + 0.5f, 0.0f, 255.0f);\n"
"    outShadow[idx] = uchar4((uchar)enc.r, (uchar)enc.g, (uchar)enc.b, 255);\n"
"    outRefl[idx] = reflOut;\n"
"}\n";

static id<MTLDevice> s_Dev;
static id<MTLCommandQueue> s_Queue;
static id<MTLComputePipelineState> s_Pipe;
static id<MTLBuffer> s_VertBuf, s_AttrBuf, s_InstBuf, s_ScratchBuf, s_ShadowBuf, s_ReflBuf;
static id<MTLAccelerationStructure> s_Blas, s_Tlas;
static NSUInteger s_VertCap, s_AttrCap, s_ScratchCap, s_OutCap, s_ReflCap, s_BlasCap, s_TlasCap;
static int s_Inited, s_Supported;
static uint32_t s_FrameIdx;
static RtStats s_Stats;

int rtInit(void)
{
    if (s_Inited) {
        return s_Supported;
    }
    s_Inited = 1;
    @autoreleasepool {
        s_Dev = MTLCreateSystemDefaultDevice();
        if (!s_Dev || ![s_Dev supportsRaytracing]) {
            fprintf(stderr, "ffx: Metal Ray Tracing not supported on this GPU\n");
            s_Supported = 0;
            return 0;
        }
        s_Queue = [s_Dev newCommandQueue];
        NSError *err = nil;
        MTLCompileOptions *opts = [[MTLCompileOptions alloc] init];
        opts.languageVersion = MTLLanguageVersion2_4;
        NSString *src = [NSString stringWithUTF8String:s_MetalRtSource];
        id<MTLLibrary> lib = [s_Dev newLibraryWithSource:src options:opts error:&err];
        if (!lib) {
            fprintf(stderr, "ffx: Metal RT shader compile error: %s\n",
                    err ? [[err localizedDescription] UTF8String] : "unknown");
            s_Supported = 0;
            return 0;
        }
        id<MTLFunction> fn = [lib newFunctionWithName:@"ffxRaytrace"];
        s_Pipe = [s_Dev newComputePipelineStateWithFunction:fn error:&err];
        if (!s_Pipe) {
            fprintf(stderr, "ffx: Metal RT pipeline error: %s\n",
                    err ? [[err localizedDescription] UTF8String] : "unknown");
            s_Supported = 0;
            return 0;
        }
        s_InstBuf = [s_Dev newBufferWithLength:sizeof(MTLAccelerationStructureInstanceDescriptor)
                                       options:MTLResourceStorageModeShared];
        MTLAccelerationStructureInstanceDescriptor *desc =
            (MTLAccelerationStructureInstanceDescriptor *)[s_InstBuf contents];
        memset(desc, 0, sizeof(*desc));
        desc->accelerationStructureIndex = 0;
        desc->mask = 0xFF;
        desc->options = MTLAccelerationStructureInstanceOptionOpaque;
        desc->transformationMatrix.columns[0] = MTLPackedFloat3Make(1.0f, 0.0f, 0.0f);
        desc->transformationMatrix.columns[1] = MTLPackedFloat3Make(0.0f, 1.0f, 0.0f);
        desc->transformationMatrix.columns[2] = MTLPackedFloat3Make(0.0f, 0.0f, 1.0f);
        desc->transformationMatrix.columns[3] = MTLPackedFloat3Make(0.0f, 0.0f, 0.0f);
        s_Supported = 1;
        fprintf(stderr, "ffx: Hardware Ray Tracing active: Metal RT (%s)\n", [[s_Dev name] UTF8String]);
    }
    return s_Supported;
}

void rtShutdown(void)
{
    @autoreleasepool {
        s_Blas = nil;
        s_Tlas = nil;
        s_VertBuf = nil;
        s_AttrBuf = nil;
        s_InstBuf = nil;
        s_ScratchBuf = nil;
        s_ShadowBuf = nil;
        s_ReflBuf = nil;
        s_Pipe = nil;
        s_Queue = nil;
        s_Dev = nil;
    }
    s_VertCap = s_AttrCap = s_ScratchCap = s_OutCap = s_ReflCap = s_BlasCap = s_TlasCap = 0;
    s_Inited = 0;
    s_Supported = 0;
}

int rtIsSupported(void)
{
    return s_Inited ? s_Supported : rtInit();
}

RtBackendKind rtBackendKind(void)
{
    return rtIsSupported() ? RT_BACKEND_METAL : RT_BACKEND_NONE;
}

const char *rtBackendName(void)
{
    return rtIsSupported() ? "Metal Hardware Ray Tracing" : "none";
}

int rtTraceFrame(const Scene3dFrame *scene, int width, int height,
                 float ofx, float ofy, float dispW, float dispH, int mode,
                 uint8_t *outShadowRgba, float *outReflRgba32f)
{
    if (!scene || !scene->hasProj || scene->triCount == 0 || mode <= RT_MODE_OFF ||
        width <= 0 || height <= 0 || !outShadowRgba || !outReflRgba32f) {
        return 0;
    }
    if (!rtIsSupported()) {
        return 0;
    }

    @autoreleasepool {
        CFAbsoluteTime t0 = CFAbsoluteTimeGetCurrent();
        NSUInteger vBytes = (NSUInteger)scene->triCount * 9 * sizeof(float);
        NSUInteger aBytes = (NSUInteger)scene->triCount * sizeof(Scene3dVertAttr);
        NSUInteger sBytes = (NSUInteger)width * (NSUInteger)height * 4;
        NSUInteger rBytes = (NSUInteger)width * (NSUInteger)height * 4 * sizeof(float);

        if (vBytes > s_VertCap) {
            s_VertCap = vBytes + (vBytes >> 1);
            s_VertBuf = [s_Dev newBufferWithLength:s_VertCap options:MTLResourceStorageModeShared];
        }
        if (aBytes > s_AttrCap) {
            s_AttrCap = aBytes + (aBytes >> 1);
            s_AttrBuf = [s_Dev newBufferWithLength:s_AttrCap options:MTLResourceStorageModeShared];
        }
        if (sBytes > s_OutCap) {
            s_OutCap = sBytes;
            s_ShadowBuf = [s_Dev newBufferWithLength:s_OutCap options:MTLResourceStorageModeShared];
        }
        if (rBytes > s_ReflCap) {
            s_ReflCap = rBytes;
            s_ReflBuf = [s_Dev newBufferWithLength:s_ReflCap options:MTLResourceStorageModeShared];
        }
        memcpy([s_VertBuf contents], scene->positions, vBytes);
        memcpy([s_AttrBuf contents], scene->attrs, aBytes);

        MTLAccelerationStructureTriangleGeometryDescriptor *geom =
            [MTLAccelerationStructureTriangleGeometryDescriptor descriptor];
        geom.vertexBuffer = s_VertBuf;
        geom.vertexStride = 3 * sizeof(float);
        geom.triangleCount = scene->triCount;
        geom.opaque = YES;

        MTLPrimitiveAccelerationStructureDescriptor *blasDesc =
            [MTLPrimitiveAccelerationStructureDescriptor descriptor];
        blasDesc.geometryDescriptors = @[ geom ];

        MTLAccelerationStructureSizes blasSizes = [s_Dev accelerationStructureSizesWithDescriptor:blasDesc];
        if (blasSizes.accelerationStructureSize > s_BlasCap) {
            s_BlasCap = blasSizes.accelerationStructureSize + (blasSizes.accelerationStructureSize >> 1);
            s_Blas = [s_Dev newAccelerationStructureWithSize:s_BlasCap];
        }

        MTLInstanceAccelerationStructureDescriptor *tlasDesc =
            [MTLInstanceAccelerationStructureDescriptor descriptor];
        tlasDesc.instancedAccelerationStructures = @[ s_Blas ];
        tlasDesc.instanceCount = 1;
        tlasDesc.instanceDescriptorBuffer = s_InstBuf;

        MTLAccelerationStructureSizes tlasSizes = [s_Dev accelerationStructureSizesWithDescriptor:tlasDesc];
        if (tlasSizes.accelerationStructureSize > s_TlasCap) {
            s_TlasCap = tlasSizes.accelerationStructureSize + 4096;
            s_Tlas = [s_Dev newAccelerationStructureWithSize:s_TlasCap];
        }

        NSUInteger needScratch = blasSizes.buildScratchBufferSize;
        if (tlasSizes.buildScratchBufferSize > needScratch) {
            needScratch = tlasSizes.buildScratchBufferSize;
        }
        if (needScratch > s_ScratchCap) {
            s_ScratchCap = needScratch + (needScratch >> 1);
            s_ScratchBuf = [s_Dev newBufferWithLength:s_ScratchCap options:MTLResourceStorageModePrivate];
        }

        id<MTLCommandBuffer> cmd = [s_Queue commandBuffer];

        id<MTLAccelerationStructureCommandEncoder> asEnc = [cmd accelerationStructureCommandEncoder];
        [asEnc buildAccelerationStructure:s_Blas descriptor:blasDesc scratchBuffer:s_ScratchBuf scratchBufferOffset:0];
        [asEnc buildAccelerationStructure:s_Tlas descriptor:tlasDesc scratchBuffer:s_ScratchBuf scratchBufferOffset:0];
        [asEnc endEncoding];

        RtUniforms u;
        memcpy(u.proj, scene->proj, sizeof(u.proj));
        memcpy(u.invProj, scene->invProj, sizeof(u.invProj));
        u.lightDir[0] = scene->lightDir[0];
        u.lightDir[1] = scene->lightDir[1];
        u.lightDir[2] = scene->lightDir[2];
        u.lightDir[3] = (float)mode;
        u.lightColor[0] = scene->lightColor[0];
        u.lightColor[1] = scene->lightColor[1];
        u.lightColor[2] = scene->lightColor[2];
        u.lightColor[3] = (float)scene->triCount;
        u.screen[0] = ofx;
        u.screen[1] = ofy;
        u.screen[2] = dispW;
        u.screen[3] = dispH;
        u.dims[0] = (uint32_t)width;
        u.dims[1] = (uint32_t)height;
        u.dims[2] = s_FrameIdx++;
        u.dims[3] = 0;

        id<MTLComputeCommandEncoder> ce = [cmd computeCommandEncoder];
        [ce setComputePipelineState:s_Pipe];
        [ce setBytes:&u length:sizeof(u) atIndex:0];
        [ce setBuffer:s_AttrBuf offset:0 atIndex:1];
        [ce setBuffer:s_ShadowBuf offset:0 atIndex:2];
        [ce setBuffer:s_ReflBuf offset:0 atIndex:3];
        [ce setAccelerationStructure:s_Tlas atBufferIndex:4];
        [ce useResource:s_Blas usage:MTLResourceUsageRead];
        MTLSize tg = MTLSizeMake(16, 16, 1);
        MTLSize grid = MTLSizeMake((NSUInteger)width, (NSUInteger)height, 1);
        [ce dispatchThreads:grid threadsPerThreadgroup:tg];
        [ce endEncoding];

        [cmd commit];
        [cmd waitUntilCompleted];

        memcpy(outShadowRgba, [s_ShadowBuf contents], sBytes);
        memcpy(outReflRgba32f, [s_ReflBuf contents], rBytes);

        s_Stats.frames++;
        s_Stats.totalTris += scene->triCount;
        s_Stats.totalRays += (unsigned long long)width * (unsigned long long)height *
                             (mode == RT_MODE_FULL ? 12ull : 7ull);
        s_Stats.lastMs = (CFAbsoluteTimeGetCurrent() - t0) * 1000.0;
    }
    return 1;
}

void rtGetStats(RtStats *out)
{
    if (out) {
        *out = s_Stats;
    }
}
