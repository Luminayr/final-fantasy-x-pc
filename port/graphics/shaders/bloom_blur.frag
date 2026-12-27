#version 450
/* Separable 9-tap Gaussian blur for bloom passes. */
#ifdef FOR_METAL
#define SAMPLED_TEX(n) layout(set = 0, binding = n) uniform sampler2D
#define UNIFORMS layout(std140, set = 0, binding = 0) uniform
#else
#define SAMPLED_TEX(n) layout(set = 2, binding = n) uniform sampler2D
#define UNIFORMS layout(std140, set = 3, binding = 0) uniform
#endif

SAMPLED_TEX(0) sourceTex;
UNIFORMS BloomBlur {
    vec4 stepUv;    /* dirX / texW, dirY / texH, invTexW, invTexH */
};

layout(location = 0) out vec4 color;

void main()
{
    vec2 uv = gl_FragCoord.xy * stepUv.zw;
    vec2 uvMin = 0.5 * stepUv.zw;
    vec2 uvMax = vec2(1.0) - uvMin;
    vec2 d1 = stepUv.xy * 1.3846153846;
    vec2 d2 = stepUv.xy * 3.2307692308;

    vec3 sum = texture(sourceTex, clamp(uv, uvMin, uvMax)).rgb * 0.2270270270;
    sum += texture(sourceTex, clamp(uv + d1, uvMin, uvMax)).rgb * 0.3162162162;
    sum += texture(sourceTex, clamp(uv - d1, uvMin, uvMax)).rgb * 0.3162162162;
    sum += texture(sourceTex, clamp(uv + d2, uvMin, uvMax)).rgb * 0.0702702703;
    sum += texture(sourceTex, clamp(uv - d2, uvMin, uvMax)).rgb * 0.0702702703;
    color = vec4(sum, 1.0);
}
