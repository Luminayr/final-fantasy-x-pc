#version 450
/* Fullscreen triangle for Ray Tracing composite pass. */
layout(location = 0) out vec2 outUV;

void main()
{
    vec2 pos = vec2((gl_VertexIndex & 1) * 2.0, (gl_VertexIndex >> 1) * 2.0);
    outUV = vec2(pos.x, 1.0 - pos.y);
    gl_Position = vec4(pos * 2.0 - 1.0, 0.0, 1.0);
}
