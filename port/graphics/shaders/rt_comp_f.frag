#version 450
/* Composites Hardware Ray Tracing shadow/AO and reflection buffers over the HW GPU display texture. */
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

void main()
{
    vec4 base = texture(uBase, inUV * uvScale.xy);
    vec2 tx = uvScale.zw;

    /* 3x3 tent filter on RT shadow/AO buffer for buttery-smooth soft shadows & RTAO */
    vec4 sh = texture(uShadow, inUV) * 4.0
            + (texture(uShadow, inUV + vec2( tx.x, 0.0)) + texture(uShadow, inUV + vec2(-tx.x, 0.0))
             + texture(uShadow, inUV + vec2(0.0,  tx.y)) + texture(uShadow, inUV + vec2(0.0, -tx.y))) * 2.0
            + (texture(uShadow, inUV + vec2( tx.x,  tx.y)) + texture(uShadow, inUV + vec2(-tx.x,  tx.y))
             + texture(uShadow, inUV + vec2( tx.x, -tx.y)) + texture(uShadow, inUV + vec2(-tx.x, -tx.y)));
    sh *= (1.0 / 16.0);

    vec4 rf = texture(uRefl, inUV) * 0.5
            + (texture(uRefl, inUV + vec2( tx.x, 0.0)) + texture(uRefl, inUV + vec2(-tx.x, 0.0))
             + texture(uRefl, inUV + vec2(0.0,  tx.y)) + texture(uRefl, inUV + vec2(0.0, -tx.y))) * 0.125;

    vec3 lit = base.rgb * mix(vec3(1.0), sh.rgb, sh.a);
    vec3 finalRgb = mix(lit, rf.rgb, rf.a);
    outColor = vec4(finalRgb, base.a);
}
