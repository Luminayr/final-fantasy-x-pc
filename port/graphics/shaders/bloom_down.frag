#version 450
/* Bloom bright-pass extraction and 4-tap Karis-weighted downsample. */
#ifdef FOR_METAL
#define SAMPLED_TEX(n) layout(set = 0, binding = n) uniform sampler2D
#define UNIFORMS layout(std140, set = 0, binding = 0) uniform
#else
#define SAMPLED_TEX(n) layout(set = 2, binding = n) uniform sampler2D
#define UNIFORMS layout(std140, set = 3, binding = 0) uniform
#endif

SAMPLED_TEX(0) sourceTex;
UNIFORMS BloomDown {
    vec4 params;    /* invSrcW, invSrcH, threshold, knee */
    vec4 bounds;    /* uvMaxX, uvMaxY, 0, 0 */
};

layout(location = 0) out vec4 color;

float luma(vec3 c)
{
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

vec3 prefilter(vec3 c)
{
    float br = max(c.r, max(c.g, c.b));
    float threshold = params.z;
    float knee = params.w;
    float soft = clamp(br - threshold + knee, 0.0, 2.0 * knee);
    soft = (soft * soft) / max(4.0 * knee, 1e-4);
    float contrib = max(soft, br - threshold) / max(br, 1e-4);
    return c * max(contrib, 0.0);
}

void main()
{
    /* Each output pixel covers 2x2 source pixels. */
    vec2 center = gl_FragCoord.xy * 2.0 * params.xy;
    vec2 halfPx = 0.5 * params.xy;
    vec2 uvMin = halfPx;
    vec2 uvMax = max(bounds.xy - halfPx, uvMin);

    vec3 a = prefilter(texture(sourceTex, clamp(center + vec2(-halfPx.x, -halfPx.y), uvMin, uvMax)).rgb);
    vec3 b = prefilter(texture(sourceTex, clamp(center + vec2( halfPx.x, -halfPx.y), uvMin, uvMax)).rgb);
    vec3 c = prefilter(texture(sourceTex, clamp(center + vec2(-halfPx.x,  halfPx.y), uvMin, uvMax)).rgb);
    vec3 d = prefilter(texture(sourceTex, clamp(center + vec2( halfPx.x,  halfPx.y), uvMin, uvMax)).rgb);

    /* Karis average suppresses single-pixel fireflies while preserving pyreflies and neon lights. */
    float wa = 1.0 / (1.0 + luma(a));
    float wb = 1.0 / (1.0 + luma(b));
    float wc = 1.0 / (1.0 + luma(c));
    float wd = 1.0 / (1.0 + luma(d));
    vec3 sum = (a * wa + b * wb + c * wc + d * wd) / (wa + wb + wc + wd);
    color = vec4(sum, 1.0);
}
