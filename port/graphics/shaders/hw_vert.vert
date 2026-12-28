#version 450
/* Native hardware GPU renderer vertex shader (Metal / Vulkan / D3D12 via SDL3 GPU). */
#ifdef FOR_METAL
#define VUNIFORMS layout(std140, set = 0, binding = 0) uniform
#else
#define VUNIFORMS layout(std140, set = 1, binding = 0) uniform
#endif

VUNIFORMS VertParams {
    vec4 vp; /* x: 2.0 / fbW, y: 2.0 / fbH, z: 0, w: 0 */
};

layout(location = 0) in vec4 inPos;   /* x, y (pixels), z (0..1), q (perspective Q, 1.0 for UV) */
layout(location = 1) in vec4 inUVFog; /* u, v (texels * q), fog (0..1), pad */
layout(location = 2) in vec4 inColor; /* normalized RGBA (PS2 0..255 -> 0..1) */

layout(location = 0) out vec2 outUV;
layout(location = 1) out vec4 outColor;
layout(location = 2) out float outFog;

void main()
{
    float q = inPos.w;
    float invQ = (q > 1e-6) ? (1.0 / q) : 1.0;
    float ndcX = inPos.x * vp.x - 1.0;
    float ndcY = 1.0 - inPos.y * vp.y;

    gl_Position = vec4(ndcX * invQ, ndcY * invQ, inPos.z * invQ, invQ);
    outUV = inUVFog.xy * invQ;
    outColor = inColor;
    outFog = inUVFog.z;
}
