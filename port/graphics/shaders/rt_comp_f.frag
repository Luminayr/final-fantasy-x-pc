#version 450
/* Composites Hardware Ray Tracing v2:
 * - Edge-aware bilateral denoiser for colored 1-bounce GI + warm/cool soft shadows
 * - Hybrid full-textured RT reflections (samples uBase at 3D BVH projected hit UV) */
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

FUNIFORMS RtCompParams {
    vec4 uvScale; /* xy: outSize / displayTexSize, zw: 1 / rtSize */
};

layout(location = 0) in vec2 inUV;
layout(location = 0) out vec4 outColor;

float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }

void main()
{
    vec2 baseUV = inUV * uvScale.xy;
    vec4 base = texture(uBase, baseUV);
    float baseL = luma(base.rgb);
    vec2 tx = uvScale.zw;

    /* 5x5 sparse bilateral filter on GI + soft shadow buffer (smooth penumbra, crisp character edges) */
    vec4 shSum = vec4(0.0);
    float wSum = 0.0;
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            vec2 off = vec2(float(dx), float(dy)) * tx * 1.35;
            vec2 suv = clamp(inUV + off, vec2(0.001), vec2(0.999));
            vec4 s = texture(uShadow, suv);
            float nl = luma(texture(uBase, suv * uvScale.xy).rgb);
            float spatial = exp(-float(dx * dx + dy * dy) * 0.18);
            float range = exp(-abs(nl - baseL) * 7.5);
            float w = spatial * range;
            shSum += s * w;
            wSum += w;
        }
    }
    vec4 sh = shSum / max(wSum, 1e-4);

    /* Decode [0..1] -> [0..2.0x] colored lighting (0.5 = neutral 1.0x) */
    vec3 giLight = sh.rgb * (255.0 / 128.0);
    vec3 lit = base.rgb * mix(vec3(1.0), giLight, sh.a);

    /* Hybrid full-textured RT reflections */
    vec4 rf = texture(uRefl, inUV);
    vec3 finalRgb = lit;
    if (rf.a > 0.01) {
        vec3 reflCol;
        if (rf.b < -0.5) {
            /* Hit a 3D surface visible on screen: sample full-res textured uBase with subtle water softness */
            vec2 ruv = clamp(rf.rg, vec2(0.002), vec2(0.998)) * uvScale.xy;
            vec2 rtx = tx * uvScale.xy * 1.2;
            reflCol = (texture(uBase, ruv).rgb * 2.0
                     + texture(uBase, ruv + vec2(rtx.x, 0.0)).rgb
                     + texture(uBase, ruv - vec2(rtx.x, 0.0)).rgb
                     + texture(uBase, ruv + vec2(0.0, rtx.y)).rgb
                     + texture(uBase, ruv - vec2(0.0, rtx.y)).rgb) * (1.0 / 6.0);
        } else {
            reflCol = rf.rgb;
        }
        finalRgb = mix(lit, reflCol, clamp(rf.a, 0.0, 0.65));
    }

    outColor = vec4(clamp(finalRgb, 0.0, 1.0), base.a);
}
