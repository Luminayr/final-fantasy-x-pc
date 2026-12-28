#version 450
/* Composites Hardware Ray Tracing v3 (Hybrid PBR + Path-Traced Relighting):
 * - Edge-aware bilateral denoiser for colored 1-bounce GI + point lights + soft sun shadows
 * - Real-time GPU Sobel normal map synthesis from high-res textures for PBR micro-bump & sheen
 * - Hybrid full-textured RT reflections sampled from pre-HUD 3D scene (uClean3d) so UI/minimap never reflects
 * - Automatic HUD preservation mask so minimap/UI stay crisp and untouched */
#ifdef FOR_METAL
#define SAMPLED_TEX(n) layout(set = 0, binding = n) uniform sampler2D
#define FUNIFORMS layout(std140, set = 0, binding = 0) uniform
#else
#define SAMPLED_TEX(n) layout(set = 2, binding = n) uniform sampler2D
#define FUNIFORMS layout(std140, set = 3, binding = 0) uniform
#endif

SAMPLED_TEX(0) uBase;
SAMPLED_TEX(1) uShadow;
SAMPLED_TEX(2) uRefl;
SAMPLED_TEX(3) uClean3d;

FUNIFORMS RtCompParams {
    vec4 uvScale; /* xy: outSize / displayTexSize, zw: 1 / rtSize */
};

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }

vec3 acesLite(vec3 x)
{
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main()
{
    vec2 baseUV = inUV * uvScale.xy;
    vec4 base = texture(uBase, baseUV);
    vec3 clean = texture(uClean3d, baseUV).rgb;
    float hudMask = smoothstep(0.012, 0.055, length(base.rgb - clean));
    float baseL = luma(clean);
    vec2 tx = uvScale.zw;
    vec2 btx = tx * uvScale.xy * 0.5;

    /* 1. GPU Sobel Normal Map synthesis from pre-HUD 3D scene for PBR micro-relief */
    float tl = luma(texture(uClean3d, baseUV + vec2(-btx.x, -btx.y)).rgb);
    float tc = luma(texture(uClean3d, baseUV + vec2(   0.0, -btx.y)).rgb);
    float tr = luma(texture(uClean3d, baseUV + vec2( btx.x, -btx.y)).rgb);
    float ml = luma(texture(uClean3d, baseUV + vec2(-btx.x,    0.0)).rgb);
    float mr = luma(texture(uClean3d, baseUV + vec2( btx.x,    0.0)).rgb);
    float bl = luma(texture(uClean3d, baseUV + vec2(-btx.x,  btx.y)).rgb);
    float bc = luma(texture(uClean3d, baseUV + vec2(   0.0,  btx.y)).rgb);
    float br = luma(texture(uClean3d, baseUV + vec2( btx.x,  btx.y)).rgb);
    float gx = (tr + 2.0 * mr + br) - (tl + 2.0 * ml + bl);
    float gy = (bl + 2.0 * bc + br) - (tl + 2.0 * tc + tr);
    vec3 microN = normalize(vec3(-gx * 2.2, -gy * 2.2, 1.0));
    vec3 microLightDir = normalize(vec3(-0.35, -0.55, 0.76));
    float microDiffuse = clamp(dot(microN, microLightDir), 0.65, 1.18);
    vec3 microHalf = normalize(microLightDir + vec3(0.0, 0.0, 1.0));
    float microSpec = pow(max(dot(microN, microHalf), 0.0), 28.0) * 0.14;

    /* 2. 5x5 sparse bilateral filter on GI + point lights + soft shadow buffer */
    vec4 shSum = vec4(0.0);
    float wSum = 0.0;
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            vec2 off = vec2(float(dx), float(dy)) * tx * 1.35;
            vec2 suv = clamp(inUV + off, vec2(0.001), vec2(0.999));
            vec4 s = texture(uShadow, suv);
            float nl = luma(texture(uClean3d, suv * uvScale.xy).rgb);
            float spatial = exp(-float(dx * dx + dy * dy) * 0.18);
            float range = exp(-abs(nl - baseL) * 7.0);
            float w = spatial * range;
            shSum += s * w;
            wSum += w;
        }
    }
    vec4 sh = shSum / max(wSum, 1e-4);

    /* Decode [0..1] -> [0..2.0x] colored RT lighting (0.5 = neutral 1.0x) */
    vec3 rtLight = sh.rgb * (255.0 / 128.0);
    float hitMask = sh.a;

    /* Apply micro-bump relief + RT lighting to the 3D scene */
    vec3 lit = clean * mix(vec3(1.0), rtLight * mix(1.0, microDiffuse, 0.55), hitMask);
    float litStrength = clamp(luma(rtLight) - 0.65, 0.0, 1.0);
    lit += rtLight * microSpec * litStrength * hitMask * (0.35 + 0.65 * baseL);

    /* 3. Hybrid full-textured RT reflections sampled strictly from pre-HUD uClean3d */
    vec4 rf = texture(uRefl, inUV);
    vec3 finalRgb = lit;
    if (rf.a > 0.01) {
        vec3 reflCol;
        if (rf.b < -0.5) {
            float emitBoost = -rf.b;
            vec2 ripple = microN.xy * 0.004;
            vec2 ruv = clamp(rf.rg + ripple, vec2(0.002), vec2(0.998)) * uvScale.xy;
            vec2 rtx = tx * uvScale.xy * 1.15;
            reflCol = (texture(uClean3d, ruv).rgb * 2.0
                     + texture(uClean3d, ruv + vec2(rtx.x, 0.0)).rgb
                     + texture(uClean3d, ruv - vec2(rtx.x, 0.0)).rgb
                     + texture(uClean3d, ruv + vec2(0.0, rtx.y)).rgb
                     + texture(uClean3d, ruv - vec2(0.0, rtx.y)).rgb) * (1.0 / 6.0);
            reflCol *= emitBoost;
        } else {
            reflCol = rf.rgb;
        }
        finalRgb = mix(lit, reflCol, clamp(rf.a, 0.0, 0.68));
    }

    /* 4. Gentle filmic tone curve on 3D scene, while keeping 2D HUD/minimap 100% crisp */
    vec3 mapped = mix(clamp(finalRgb, 0.0, 1.0), acesLite(finalRgb * 1.12), 0.35 * hitMask);
    vec3 outRgb = mix(mapped, base.rgb, hudMask);
    outColor = vec4(outRgb, base.a);
}
