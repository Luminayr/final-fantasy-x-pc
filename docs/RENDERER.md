# Display and controls

Use `--window` for the GPU renderer or `--window --renderer soft` for the CPU renderer. Both window modes need SDL 3.
Escape opens the [settings](PLATFORM.md#escape-menu). F2 cycles through GPU, software and blank output. F11 toggles fullscreen. Hold Tab to run as fast as possible.

The arrow keys are the directional pad. X, C, Z and V are Cross, Circle, Square and Triangle. Return is Start and Backspace
is Select. Q and E are L1 and R1, 1 and 3 are L2 and R2. WASD and IJKL move the two sticks, F and G press them.
A connected controller and a pad script can also supply input. The settings can change the keys and buttons.

## Wide screens

16:10, 16:9 and 21:9 (64:27) show more of a scene at the sides. The frame buffer keeps its 512 pixels per row: the projections make
everything narrower by `ffxWide`, and the window shows the frame wider. So a wide picture has coarser pixels, most of all in 21:9; a higher
[internal resolution](#internal-resolution) makes up for it.
At 4:3 `ffxWide` is 1 and nothing changes.

- `MsScreenMatrix`, `rcbgSetProjectionMatrixSub` and the calls of `sceVu0ViewScreenMatrix` for scenes use the factor, as do the
  clip matrices and `yiRender_setfrustum`, which decides what part of a map is drawn.
- Painted backgrounds (`rcbgLayerPackQuad`, `rcbgLayerPackGrid`) keep their shape and fit the characters in front of them. Most are
  512 pixels wide, so the sides stay black until somebody adds more picture there.
- So do the pictures that event scripts lay over the scene (`AtelExecDrawShape`): logos, title, names in the credits. A frame with
  a painted background or such a picture counts as a scene (`ffxWidePainted`), even with nothing in 3D.
- Windows and texts have fixed places. `Sg_MainLoop` tells where they begin (`ffxWidePart`), and `gif.c` makes them narrower
  around the middle, except for what covers the whole width, such as fades. At 1x they take two samples per pixel (`GS_NARROW`).
- `MsRotTransPers` gives places for windows and cursors over characters, so it undoes the factor.
- Movies, the full-screen menus and frames with nothing of a scene stay 4:3 with black bars.

PNG files hold the frame buffer: stretch those of wide scenes to the shape. The game never meant the sides to be seen. Of 33 events
looked at in 16:9, one (60) has a gap in a wall there; people may also stand still or appear at the edge.

## Internal resolution

`--scale N` or "Resolution" in the menu: the GPU renderer draws N x N samples of every pixel, N from 1 to 5. The game does not
know. 1 is the original picture, byte for byte. The software renderer always draws at 1.

- The GPU buffer holds N x N copies of the GS memory (4 MB each). Copy `sy * N + sx` has sample (sx, sy) of each pixel, all in the
  GS's own order, so every format and every overlap of buffers works as before. Copy 0 is what the PS2 would have (almost: textures
  may come from a finer mipmap); it goes back to main memory when the game reads. Data the game sends goes into all copies.
- `gsSetup` multiplies the vertices by N; from there on x and y count samples. Points become N x N samples, lines N wide.
- A texture comes from copy 0, except if it is a picture that was drawn before and is copied one to one (`exact`). Then each sample
  is copied from its own copy, so passes over the whole screen stay sharp. Pictures copied larger, smaller or turned are read at 1x.
- Sprites and straight rectangles do not sample past the middle of their last texel (`tx0` to `ty1`): the neighbour in the texture
  would show there. `bias` keeps the choice of the mipmap that fits the finer grid.
- The game shows the mean of each line and the next against flicker on a television (two circuits, one line apart). With N above 1
  they are one sample apart, or every edge would be drawn twice.

Movies, painted backgrounds, letters and textures have no more detail than on the disc. PNG files have the higher resolution too.

## Captures

    build/ffx --disc PATH --renderer soft --pad tests/new_game.pad --clock 20260101120000 --render-from 34500 --screenshot 35000 frame.png --vsyncs 35001

Use `--renderer gs` on an SDL build to compare. For periodic captures create the destination directory first, then use
`--screenshots N DIR`. With `--sparse` the renderer starts eight vertical blanks before each capture. Earlier frame buffer
contents can matter for fades and other effects. Compare pictures from runs with identical sound settings and input.

The front end keeps the GS state and memory, receives packets and sets up primitives. The software renderer compiles
`gs_pixel.h` as C. The GPU renderer uses the same file in a compute shader. After changing it or `gs_state.h`, run
`python3 port/graphics/shaders/generate.py` with glslc and spirv-cross available.

## Coverage and transfers

With AA1, the rasterizer estimates edge coverage on the short axis of a line or triangle edge. Edge pixels blend
without writing depth. See the [GS manual supplement](https://github.com/glampert/ps2docs/blob/main/markdown/GS_Users_Manual_Supplement.md).
Coverage and shading have not been compared against a console. Small GPU and CPU differences remain on textured geometry.

The DMA decoder keeps VIF0 and VIF1 commands separate. VIF0 sends UNPACK data to the 4 KiB used by the game's
VU0 helpers and MPG instructions to the 4 KiB program memory. Launching those instructions is still a stub.
The disc-free `graphics` test exercises AA1, DMA and address wrapping.

## PAL movie fields

The disc uses a custom packet header in place of MPEG picture coding extensions. There is no
`picture_structure`, `progressive_frame` or `top_field_first` bit to copy. The IPU commands request frame
DCT, and the game predicts each macroblock with a single motion vector. Combs are present even in
the luma of independently decoded intra pictures.

During full-screen playback the game waits for the saved CSR field, swaps buffers and uses circuit 2
with SMODE2.INT set and FFMD clear. At Besaid, DISPFB2 alternates between pages 0 and 130 every two
vertical blanks. The first blank of each pair has CSR.FIELD clear. The next picture can already have
been decoded into the other buffer. We record the result of the luma test at upload by destination
page and look up the page actually on screen. The normal two-circuit game presentation is unaffected.

The PAL disc mixes different moments on alternating lines in 52 of 53 streams. The exception in the
visible-comb test is movie ID 50. Many sequences have two clean pictures followed by three combed
ones, but the phase can change at cuts. A field pair is selected when at least two macroblocks have
eight strong five-line alternations each. Comparing previous even rows with neighbouring current odd
rows and vice versa gives an estimate of field order. Most sequences start with the bottom field,
while movie 72 favours the top field. Fine patterns, cuts and very small movements can fool these
tests. Both renderers keep the selected lines intact and fill gaps from their nearest neighbours
at each 50 Hz blank. Pictures without detected combs retain every line.
