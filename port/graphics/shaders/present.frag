#version 450
#extension GL_GOOGLE_include_directive : require
#define GLSL
#include "../../include/gs_state.h"
#ifdef FOR_METAL
#define READ_BUFFER(n) layout(std430, set = 0, binding = 1 + n) readonly buffer
#define UNIFORMS layout(std140, set = 0, binding = 0) uniform
#else
#define READ_BUFFER(n) layout(std430, set = 2, binding = n) readonly buffer
#define UNIFORMS layout(std140, set = 3, binding = 0) uniform
#endif
#include "display.glsl"

layout(location = 0) out vec4 color;

void main()
{
    color = displayPixel(ivec2(gl_FragCoord.xy));
}
