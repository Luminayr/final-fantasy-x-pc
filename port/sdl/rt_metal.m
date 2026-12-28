/* Apple Silicon Hardware Ray Tracing backend using Metal Ray Tracing
 * (MTLAccelerationStructure BLAS/TLAS + metal::raytracing::intersector<triangle_data>). */
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#include "../graphics/rt_backend.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

typedef struct RtUniforms {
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
"    device uchar4 *outRefl [[buffer(3)]],\n"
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
"        outShadow[idx] = uchar4(255, 255, 255, 0);\n"
"        outRefl[idx] = uchar4(0, 0, 0, 0);\n"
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
"        outShadow[idx] = uchar4(255, 255, 255, 0);\n"
"        outRefl[idx] = uchar4(0, 0, 0, 0);\n"
"        return;\n"
"    }\n"
"\n"
"    uint triId = hit.primitive_id;\n"
"    Scene3dVertAttr attr = attrs[triId];\n"
"    float3 n = normalize(float3(attr.normal));\n"
"    if (dot(n, rayDir) > 0.0f) n = -n;\n"
"    float3 hitPos = primary.origin + rayDir * hit.distance;\n"
"    float3 origin = hitPos + n * max(0.85f, hit.distance * 0.0035f);\n"
"    int mode = (int)u.lightDir.w;\n"
"\n"
"    float shadowFactor = 1.0f;\n"
"    float aoFactor = 1.0f;\n"
"    float3 reflColor = float3(0.0f);\n"
"    float reflWeight = 0.0f;\n"
"\n"
"    float rnd = hash12(float2(gid) + float2((float)(u.dims.z & 63u) * 1.73f, 7.19f));\n"
"    float3 t1 = makeTangent(n);\n"
"    float3 t2 = cross(n, t1);\n"
"\n"
"    /* 1. Hardware Ray-Traced Soft Shadows (mode 1 = shadows, mode 3 = full) */\n"
"    if (mode == 1 || mode == 3) {\n"
"        float3 ldir = normalize(u.lightDir.xyz);\n"
"        float ndotl = dot(n, ldir);\n"
"        if (ndotl > 0.04f) {\n"
"            float3 lt1 = makeTangent(ldir);\n"
"            float3 lt2 = cross(ldir, lt1);\n"
"            intersector<triangle_data, instancing> shadowInter;\n"
"            shadowInter.assume_geometry_type(geometry_type::triangle);\n"
"            shadowInter.force_opacity(forced_opacity::opaque);\n"
"            shadowInter.accept_any_intersection(true);\n"
"            float lit = 0.0f;\n"
"            const int SAMPLES = 4;\n"
"            for (int s = 0; s < SAMPLES; s++) {\n"
"                float ang = (rnd + (float)s * 0.25f) * 6.2831853f;\n"
"                float rad = 0.055f * (0.45f + 0.55f * ((float)s / (float)SAMPLES));\n"
"                ray sr;\n"
"                sr.origin = origin;\n"
"                sr.direction = normalize(ldir + lt1 * (cos(ang) * rad) + lt2 * (sin(ang) * rad));\n"
"                sr.min_distance = 0.5f;\n"
"                sr.max_distance = 1200.0f;\n"
"                auto sh = shadowInter.intersect(sr, tlas);\n"
"                if (sh.type != intersection_type::triangle) {\n"
"                    lit += 1.0f;\n"
"                }\n"
"            }\n"
"            lit *= (1.0f / (float)SAMPLES);\n"
"            /* Characters get softer self-shadowing; ground/architecture get crisp shadows */\n"
"            float minShadow = (attr.matFlags & 1u) ? 0.72f : 0.52f;\n"
"            shadowFactor = mix(minShadow, 1.0f, lit);\n"
"        }\n"
"    }\n"
"\n"
"    /* 2. Hardware Ray-Traced Ambient Occlusion (mode 3 = full) */\n"
"    if (mode == 3) {\n"
"        intersector<triangle_data, instancing> aoInter;\n"
"        aoInter.assume_geometry_type(geometry_type::triangle);\n"
"        aoInter.force_opacity(forced_opacity::opaque);\n"
"        aoInter.accept_any_intersection(true);\n"
"        float occ = 0.0f;\n"
"        const int AO_SAMPLES = 4;\n"
"        for (int s = 0; s < AO_SAMPLES; s++) {\n"
"            float a = (rnd + (float)s * 0.25f) * 6.2831853f;\n"
"            float r = 0.45f + 0.35f * ((float)(s & 1));\n"
"            float z = sqrt(max(0.05f, 1.0f - r * r));\n"
"            float3 dir = normalize(t1 * (cos(a) * r) + t2 * (sin(a) * r) + n * z);\n"
"            ray ar;\n"
"            ar.origin = origin;\n"
"            ar.direction = dir;\n"
"            ar.min_distance = 0.25f;\n"
"            ar.max_distance = 28.0f;\n"
"            auto ah = aoInter.intersect(ar, tlas);\n"
"            if (ah.type == intersection_type::triangle) {\n"
"                occ += 1.0f;\n"
"            }\n"
"        }\n"
"        aoFactor = mix(1.0f, 0.62f, occ * (1.0f / (float)AO_SAMPLES));\n"
"    }\n"
"\n"
"    /* 3. Hardware Ray-Traced Reflections (mode 2 = reflections, mode 3 = full) */\n"
"    if ((mode == 2 || mode == 3) && ((attr.matFlags & 2u) != 0u)) {\n"
"        float3 rdir = reflect(rayDir, n);\n"
"        ray rr;\n"
"        rr.origin = origin;\n"
"        rr.direction = rdir;\n"
"        rr.min_distance = 0.5f;\n"
"        rr.max_distance = 6000.0f;\n"
"        auto rh = inter.intersect(rr, tlas);\n"
"        float ndotv = clamp(dot(n, -rayDir), 0.0f, 1.0f);\n"
"        float fresnel = 0.16f + 0.42f * pow(1.0f - ndotv, 3.0f);\n"
"        if (rh.type == intersection_type::triangle) {\n"
"            Scene3dVertAttr ra = attrs[rh.primitive_id];\n"
"            float3 rn = normalize(float3(ra.normal));\n"
"            float shade = 0.55f + 0.45f * clamp(fabs(dot(rn, normalize(u.lightDir.xyz))), 0.0f, 1.0f);\n"
"            reflColor = clamp(ra.color.rgb * shade, 0.0f, 1.0f);\n"
"            reflWeight = fresnel;\n"
"        } else {\n"
"            /* Sky/horizon reflection tint on miss */\n"
"            float up = clamp(-rdir.y * 0.5f + 0.5f, 0.0f, 1.0f);\n"
"            reflColor = mix(float3(0.45f, 0.58f, 0.72f), float3(0.18f, 0.36f, 0.62f), up);\n"
"            reflWeight = fresnel * 0.35f;\n"
"        }\n"
"    }\n"
"\n"
"    float lum = clamp(shadowFactor * aoFactor, 0.35f, 1.0f);\n"
"    uchar l8 = (uchar)clamp(lum * 255.0f + 0.5f, 0.0f, 255.0f);\n"
"    outShadow[idx] = uchar4(l8, l8, l8, 255);\n"
"    outRefl[idx] = uchar4(\n"
"        (uchar)clamp(reflColor.r * 255.0f + 0.5f, 0.0f, 255.0f),\n"
"        (uchar)clamp(reflColor.g * 255.0f + 0.5f, 0.0f, 255.0f),\n"
"        (uchar)clamp(reflColor.b * 255.0f + 0.5f, 0.0f, 255.0f),\n"
"        (uchar)clamp(reflWeight * 255.0f + 0.5f, 0.0f, 255.0f)\n"
"    );\n"
"}\n";

static id<MTLDevice> s_Dev;
static id<MTLCommandQueue> s_Queue;
static id<MTLComputePipelineState> s_Pipe;
static id<MTLBuffer> s_VertBuf, s_AttrBuf, s_InstBuf, s_ScratchBuf, s_ShadowBuf, s_ReflBuf;
static id<MTLAccelerationStructure> s_Blas, s_Tlas;
static NSUInteger s_VertCap, s_AttrCap, s_ScratchCap, s_OutCap, s_BlasCap, s_TlasCap;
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
    s_VertCap = s_AttrCap = s_ScratchCap = s_OutCap = s_BlasCap = s_TlasCap = 0;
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
                 uint8_t *outShadowRgba, uint8_t *outReflRgba)
{
    if (!scene || !scene->hasProj || scene->triCount == 0 || mode <= RT_MODE_OFF ||
        width <= 0 || height <= 0 || !outShadowRgba || !outReflRgba) {
        return 0;
    }
    if (!rtIsSupported()) {
        return 0;
    }

    @autoreleasepool {
        CFAbsoluteTime t0 = CFAbsoluteTimeGetCurrent();
        NSUInteger vBytes = (NSUInteger)scene->triCount * 9 * sizeof(float);
        NSUInteger aBytes = (NSUInteger)scene->triCount * sizeof(Scene3dVertAttr);
        NSUInteger oBytes = (NSUInteger)width * (NSUInteger)height * 4;

        if (vBytes > s_VertCap) {
            s_VertCap = vBytes + (vBytes >> 1);
            s_VertBuf = [s_Dev newBufferWithLength:s_VertCap options:MTLResourceStorageModeShared];
        }
        if (aBytes > s_AttrCap) {
            s_AttrCap = aBytes + (aBytes >> 1);
            s_AttrBuf = [s_Dev newBufferWithLength:s_AttrCap options:MTLResourceStorageModeShared];
        }
        if (oBytes > s_OutCap) {
            s_OutCap = oBytes;
            s_ShadowBuf = [s_Dev newBufferWithLength:s_OutCap options:MTLResourceStorageModeShared];
            s_ReflBuf = [s_Dev newBufferWithLength:s_OutCap options:MTLResourceStorageModeShared];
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

        memcpy(outShadowRgba, [s_ShadowBuf contents], oBytes);
        memcpy(outReflRgba, [s_ReflBuf contents], oBytes);

        s_Stats.frames++;
        s_Stats.totalTris += scene->triCount;
        s_Stats.totalRays += (unsigned long long)width * (unsigned long long)height *
                             (mode == RT_MODE_FULL ? 8ull : 3ull);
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
