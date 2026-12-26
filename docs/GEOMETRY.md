# Geometry in the PAL renderer

This describes the reference in commit `3c0b2662`. For the direct calls see [Renderer](RENDERER.md#geometry).

Addresses below count 16-byte vectors in the unpacked data. Program counters (PCs) count pairs
of instructions. Each start sets up a pass. A continuation runs from the instruction after the
end bit and its delay slot. TOP is the current half of the input buffer. See the [survey](ROADMAP.md#vu1-measurements)
for the scope of the observations.

## Maps

`yiRender_setupparamVU1` supplies bounds at 0, the clip centre and scale at 1 and 2, fog at 3,
masks at 4 and 5, animation parameters in the high lanes of 5, and colour scale and bias at 6 and 7. The screen matrix starts at
8, camera at 12 and the two local transforms at 16 and 20. Matrices occupy four columns.
Transforming a vector accumulates the products in x, y, z, w order, with a rounding step after
each multiply and add. The reference flushes denormals and rounds towards zero.

- Start 0 branches to 54. First multiply 20 by 16, then apply 12. Keep that result at 36 for
  clipping. Apply 8 and put the result at 52 and in four registers for projection. Resume at 84.
- Start 2 branches to 455. It also forms 32 × (12 × 20) at 40. On resume at 490 it transforms
  the second stream with the first three columns of this matrix. Its x and z components become
  texture coordinates in the range obtained by adding one and halving. Set Q to one and convert
  to fixed point with twelve fractional bits before running the triangle loop.
- The program also has an entry at 4 with a separate loop at 715. Neither this nor the utility
  entries at 6 through 14 appeared in the survey. Keep track of any new starts during conversion.

TOP[0].x is the triangle count. TOP[0].y and .z are offsets to the attribute streams and output
packet. Each of the three streams holds three vectors per triangle, in colour, texture, position
order. Colours are already shaded on the observed paths. TOP[1].x selects a preprocessing step at
242. Modes 1, 3 and 4 interpolate positions, texture coordinates and colours respectively, using
the factor at 5.w. Mode 5 scrolls texture coordinates using 5.w and 5.z. Position interpolation
preserves w. The texture conversions at 339 and 373 use twelve and four fractional bits respectively.

The ordinary loop at 117 projects the three positions. Divide xyz and the three texture components
by projected w. Fog is 255 plus projected w times 3.x, limited first above by 255 and then below
by 3.y. Convert position and fog with four fractional bits. The output starts with six vectors
of tags and state followed by STQ, RGBA and XYZF per vertex. Test the screen winding and the three
normalised positions against the clip bounds. The final vertex carries the rejection and clipping
flags. The last triangle needs its own flag calculation after the loop. If 5.y is set, PC 208
scales and offsets all four colour channels and clamps them to 0 through 255.

At 946 the program revisits triangles flagged for clipping. It transforms the original positions
with 36, clips polygons against the depth and four side planes, interpolates attributes, projects
the result and appends new runs. The two work areas alternate. If a run was added, move the end
bit to the last tag. Both paths submit the packet at TOP + TOP[0].z.

## Characters

`Ch_CreateVu1Packet` chooses the pass per part. Start 2 loads the screen transform at 0, shadow
clip matrix at 8, clip transform at 12, light colours and ambient term at 16, light directions
at 20 and fog at 38. Start 0 updates the material multiplier from 35. The remaining starts come
in pairs. The second of each pair skips the winding test.

- 4 and 6 draw the lit surface. The first continuation at 44 includes the two leading state
  vectors. Subsequent runs resume at 54.
- 8 and 10 add a specular pass at 341. It uses the normal and direction to the camera to generate
  projected texture coordinates and copies the first pass's rejection flags.
- 12 and 14 add a shadow pass at 277 using the screen transform at 4, its own clip transform,
  constant fog and two output vectors per vertex.
- 16 and 18 combine the two extra passes. Only 16 was observed in the survey.

The input at TOP + 2 begins with a GIF tag. The low 15 bits give the vertex count. Runs of
texture data, normals and positions follow. PC 182 distinguishes a single run from subruns
with a count in the first texture vector's w lane. The surface output tag is at TOP + 185.
The routine at 198 projects the position and separately computes homogeneous clip coordinates.
Transform the normal by the three light directions, discard negative contributions, combine
the light colours and ambient term, apply the material, clamp RGB to 0 through 255 and truncate.
Alpha comes from the material. The output preserves the texture vector, then supplies colour and
fixed-point position with fog. The last three clip results and alternating strip winding control
the draw-disable bit on the last vertex of each triangle.

Shadow packets start at TOP + 366. Copy the three state vectors at 23 and the list or strip tag
at 28 or 27. The shadow repeats the clip test without winding. A rejected vertex replaces the fog
word with 0x8000. End with the state at 26 and a zero count in the tag at 25.

For highlights, normalise the vector from the eye at 33 to the vertex. Subtract the normal times
its dot product with 34.xyz scaled by 34.w. Project onto the basis at 30, multiply by 33.w and
add 0.5. Multiply those two coordinates and one by the reciprocal of screen w. Colour comes from
29. Reuse the surface fog and rejection bits. The combined pass writes over the surface packet
at TOP + 183 after submitting the shadow. The highlight alone reuses the input at TOP.

## Map files

`yi_17A9C0.c` reads each node after its 64-byte header. The file already holds compressed
groups, so the game can pass them to the renderer directly. The first ten vectors describe
a group. A four-register material update can precede the triangles. The attribute streams
are RGBA bytes, signed 16-bit texture pairs and float position triples. Row values supply
the two missing texture lanes and position w. An animated group may include a fourth
stream. Material transfers can occur between groups. The game still chooses the camera
and sort order and controls the animation, clipping and colour adjustment per object.
