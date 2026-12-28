#version 450
/* Composites Hardware Ray Tracing v3 (Hybrid PBR + Path-Traced Relighting):
 * - Edge-aware bilateral denoiser for colored 1-bounce GI + point lights + soft sun shadows
 * - Real-time GPU Sobel normal map synthesis applied ONLY to environment geometry (never smooth skin/eyes)
 * - Smooth bilinear-interpolated full-res RT reflections sampled from pre-HUD 3D scene (uClean3d)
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

    /* Read center surface class from uShadow.a: 0 = sky/miss, 0.5 = character (smooth), 1.0 = environment */
    float centerClass = texture(uShadow, inUV).a;
    float hitMask = smoothstep(0.08, 0.35, centerClass);
    float envBumpMask = smoothstep(0.72, 0.92, centerClass); /* 0.0 on characters (smooth skin/eyes!), 1.0 on stone/sand */

    /* 1. GPU Sobel Normal Map synthesis — applied ONLY on environment geometry, NEVER on characters */
    float microDiffuse = 1.0;
    float microSpec = 0.0;
    vec2 microXY = vec2(0.0);
    if (envBumpMask > 0.01) {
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
        vec3 microN = normalize(vec3(-gx * 1.9, -gy * 1.9, 1.0));
        vec3 microLightDir = normalize(vec3(-0.35, -0.55, 0.76));
        microDiffuse = mix(1.0, clamp(dot(microN, microLightDir), 0.72, 1.15), envBumpMask * 0.50);
        vec3 microHalf = normalize(microLightDir + vec3(0.0, 0.0, 1.0));
        microSpec = pow(max(dot(microN, microHalf), 0.0), 28.0) * 0.12 * envBumpMask;
        microXY = microN.xy * envBumpMask;
    }

    /* 2. 5x5 sparse bilateral filter on GI + point lights + soft shadow buffer */
    vec3 shSum = vec3(0.0);
    float wSum = 0.0;
    for (int dy = -2; dy <= 2; dy++) {
        for (int dx = -2; dx <= 2; dx++) {
            vec2 off = vec2(float(dx), float(dy)) * tx * 1.25;
            vec2 suv = clamp(inUV + off, vec2(0.001), vec2(0.999));
            vec4 s = texture(uShadow, suv);
            float nl = luma(texture(uClean3d, suv * uvScale.xy).rgb);
            float spatial = exp(-float(dx * dx + dy * dy) * 0.20);
            float range = exp(-abs(nl - baseL) * 7.5);
            /* Keep character & environment lighting separate across silhouettes */
            float clsW = exp(-abs(s.a - centerClass) * 6.0);
            float w = spatial * range * clsW;
            shSum += s.rgb * w;
            wSum += w;
        }
    }
    vec3 shRgb = shSum / max(wSum, 1e-4);

    /* Decode [0..1] -> [0..3.0x] HDR colored RT lighting (85/255 = neutral 1.0x) */
    vec3 rtLight = shRgb * (255.0 / 85.0);

    /* Apply RT relighting (smooth on characters, micro-relieved on environment) */
    vec3 lit = clean * mix(vec3(1.0), rtLight * microDiffuse, hitMask);
    float litStrength = clamp(luma(rtLight) - 0.55, 0.0, 1.5);
    lit += rtLight * microSpec * litStrength * hitMask * (0.35 + 0.65 * baseL);

    /* 3. Smooth high-res RT reflections: bilinear-interpolate reflection UV across 2x2 RT texels
     * before sampling full-resolution uClean3d so water/floor reflections are razor-sharp at 4x scale. */
    vec2 rtCoord = inUV / tx - 0.5;
    vec2 f = fract(rtCoord);
    vec2 uv00 = (floor(rtCoord) + 0.5) * tx;
    vec4 r00 = texture(uRefl, clamp(uv00, tx * 0.5, 1.0 - tx * 0.5));
    vec4 r10 = texture(uRefl, clamp(uv00 + vec2(tx.x, 0.0), tx * 0.5, 1.0 - tx * 0.5));
    vec4 r01 = texture(uRefl, clamp(uv00 + vec2(0.0, tx.y), tx * 0.5, 1.0 - tx * 0.5));
    vec4 r11 = texture(uRefl, clamp(uv00 + tx, tx * 0.5, 1.0 - tx * 0.5));

    float w00 = (1.0 - f.x) * (1.0 - f.y);
    float w10 = f.x * (1.0 - f.y);
    float w01 = (1.0 - f.x) * f.y;
    float w11 = f.x * f.y;

    float reflAlpha = r00.a * w00 + r10.a * w10 + r01.a * w01 + r11.a * w11;
    vec3 finalRgb = lit;
    if (reflAlpha > 0.01) {
        /* Interpolate screen-space hit UV only across neighbors that also hit on-screen (b < -0.5) */
        vec2 uvAcc = vec2(0.0);
        float emitAcc = 0.0;
        float uvW = 0.0;
        vec3 fbAcc = vec3(0.0);
        float fbW = 0.0;

        if (r00.a > 0.01) { if (r00.b < -0.5) { uvAcc += r00.rg * w00; emitAcc += (-r00.b) * w00; uvW += w00; } else { fbAcc += r00.rgb * w00; fbW += w00; } }
        if (r10.a > 0.01) { if (r10.b < -0.5) { uvAcc += r10.rg * w10; emitAcc += (-r10.b) * w10; uvW += w10; } else { fbAcc += r10.rgb * w10; fbW += w10; } }
        if (r01.a > 0.01) { if (r01.b < -0.5) { uvAcc += r01.rg * w01; emitAcc += (-r01.b) * w01; uvW += w01; } else { fbAcc += r01.rgb * w01; fbW += w01; } }
        if (r11.a > 0.01) { if (r11.b < -0.5) { uvAcc += r11.rg * w11; emitAcc += (-r11.b) * w11; uvW += w11; } else { fbAcc += r11.rgb * w11; fbW += w11; } }

        vec3 reflCol = vec3(0.0);
        if (uvW > 0.001) {
            vec2 ruvBase = uvAcc / uvW;
            float emitBoost = emitAcc / uvW;
            vec2 ripple = microXY * 0.002;
            vec2 ruv = clamp(ruvBase + ripple, vec2(0.002), vec2(0.998)) * uvScale.xy;
            reflCol = texture(uClean3d, ruv).rgb * emitBoost;
            if (fbW > 0.001) {
                reflCol = mix(reflCol, fbAcc / fbW, fbW / (uvW + fbW));
            }
        } else if (fbW > 0.001) {
            reflCol = fbAcc / fbW;
        }
        finalRgb = mix(lit, reflCol, clamp(reflAlpha, 0.0, 0.65));
    }

    /* 4. Filmic ACES tone mapping for rich HDR relighting, keeping 2D HUD/minimap 100% crisp */
    vec3 mapped = mix(clamp(finalRgb, 0.0, 1.0), acesLite(finalRgb * 1.06), 0.72 * hitMask);
    vec3 outRgb = mix(mapped, base.rgb, hudMask);
    outColor = vec4(outRgb, base.a);
}
