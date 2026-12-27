#version 450
/* Sub-frame temporal interpolation pass for high-refresh presentation (60/120/144Hz/Monitor).
 * Uses camera/character motion vectors with edge-aware confidence and automatic scene-cut snap. */
#ifdef FOR_METAL
#define SAMPLED_TEX(n) layout(set = 0, binding = n) uniform sampler2D
#define UNIFORMS layout(std140, set = 0, binding = 0) uniform
#else
#define SAMPLED_TEX(n) layout(set = 2, binding = n) uniform sampler2D
#define UNIFORMS layout(std140, set = 3, binding = 0) uniform
#endif

SAMPLED_TEX(0) prevTex;
SAMPLED_TEX(1) currTex;
UNIFORMS InterpParams {
    vec4 size;      /* invTexW, invTexH, uvMaxX, uvMaxY */
    vec4 motion;    /* flowX, flowY, alpha (0..1), cutFlag (0 or 1) */
};

layout(location = 0) out vec4 color;

vec3 fetchTex(sampler2D tex, vec2 uv)
{
    vec2 halfPx = 0.5 * size.xy;
    vec2 uvMax = max(size.zw - halfPx, halfPx);
    return texture(tex, clamp(uv, halfPx, uvMax)).rgb;
}

void main()
{
    vec2 uv = gl_FragCoord.xy * size.xy;
    float alpha = clamp(motion.z, 0.0, 1.0);

    if (motion.w > 0.5 || alpha >= 0.999) {
        color = vec4(fetchTex(currTex, uv), 1.0);
        return;
    }
    if (alpha <= 0.001) {
        color = vec4(fetchTex(prevTex, uv), 1.0);
        return;
    }

    vec3 cPrev = fetchTex(prevTex, uv);
    vec3 cCurr = fetchTex(currTex, uv);
    float staticDiff = length(cCurr - cPrev);

    /* Keep static HUD/UI elements razor-sharp with zero temporal ghosting. */
    if (staticDiff < 0.015) {
        color = vec4(cCurr, 1.0);
        return;
    }

    vec2 flow = motion.xy;
    float flowLen = length(flow);
    if (flowLen > 0.0001) {
        vec3 wPrev = fetchTex(prevTex, uv - flow * alpha);
        vec3 wCurr = fetchTex(currTex, uv + flow * (1.0 - alpha));
        float warpDiff = length(wCurr - wPrev);
        vec3 warped = mix(wPrev, wCurr, alpha);
        vec3 blended = mix(cPrev, cCurr, alpha);
        /* Confidence: prefer motion-compensated warp when it matches better than static pixels. */
        float conf = 1.0 - smoothstep(0.04, 0.25, warpDiff - staticDiff * 0.5);
        color = vec4(mix(blended, warped, conf), 1.0);
    } else {
        color = vec4(mix(cPrev, cCurr, alpha), 1.0);
    }
}
