/* Where SDL's GPU interface expects the resources of a compute shader (SDL_CreateGPUComputePipeline):
 * SPIR-V and HLSL have a set for what is only read (0), what is written (1) and uniforms (2); in Metal all buffers share one
 * list, uniforms first, then what is only read, then what is written. */
#ifdef FOR_METAL
#define READ_BUFFER(n) layout(std430, set = 0, binding = 1 + n) readonly buffer
#define WRITE_BUFFER(n) layout(std430, set = 0, binding = 1 + READ_BUFFERS + n) buffer
#define WRITE_IMAGE(n) layout(set = 0, binding = n, rgba8) uniform writeonly image2D
#define UNIFORMS layout(std140, set = 0, binding = 0) uniform
#else
#define READ_BUFFER(n) layout(std430, set = 0, binding = n) readonly buffer
#define WRITE_BUFFER(n) layout(std430, set = 1, binding = n) buffer
#define WRITE_IMAGE(n) layout(set = 1, binding = n, rgba8) uniform writeonly image2D
#define UNIFORMS layout(std140, set = 2, binding = 0) uniform
#endif
