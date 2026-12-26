# From a running program to a full port

The logic of the game is native already: 220,000 lines of C in `src/game` and the code of 584 effects, compiled for the host. What is still a PS2
is around it: how it draws, how it makes sound, where its data lies and what a second is. This page says in which order that goes, and
when a step is done. Mods come after step 3, because they need its interface.

## Where it stands (26 December 2026)

| Part | Now | Measured |
|---|---|---|
| 3D | maps and characters use C geometry and submit to the GS rasterizer. The GPU samples uploaded images directly and reads prior drawing from packed targets | The reference ran two VU1 programs with eleven start PCs plus continuations. The instruction sample covers eight of the starts in 79 probes. Maps took 44.34% and characters 55.66% of the executed VU1 instructions in this sample. |
| Effects | call shared functions of the game | 20 of 3131 generated files name GIF, VIF or DMA themselves (search by name) |
| 2D | packets as well; wide screens move windows in `gif.c` after the fact | drawing code in about 60 files of `src/game` |
| Textures | host images with named sources and separate palettes, plus tiles for partial updates | encounter 38207488 used 157,332 direct bindings and sent 3,137 images to the GPU over 300 blanks |
| Sound | the disc's driver runs in an interpreter of the IO processor | two servers; the game's side is 2,200 lines in `src/game/sqs` |
| Memory | 48 MB stand for the PS2's, pointers in them have 32 bits | 3,600 uses of the macros in `src` and `include`, 22,500 in generated overlays |
| Time | 50 vertical blanks a second, everything counts frames | |
| Story | tested through the Kilika trials and Lord Ochu to the S.S. Winno, including the nineteenth reload in both sound modes | the rest of the game has only been entered scene by scene |

### VU1 measurements

Build `3c0b2662` to repeat the final comparison. Its successor `1f37e721` only extends the story test
and documentation and is the last commit with the option. Its `--vu1 check` runs the two interpreters
and checks the [C geometry](GEOMETRY.md) against the instruction interpreter. Use `--vu1 blocks`
for the old renderer and `--vu1 native` for direct geometry on the same revision.

The original counter indexed 512 instructions. VU1 has 2048. The map upload at address 1024 therefore
replaced the counter's entry for address 0. Its hash `DBE0A0F6` described just that later chunk.
For each contiguous MPG upload from address 0, start at 2166136261 and for each 32-bit word in order
XOR it into the accumulator and multiply by 16777619 modulo 2^32. Count the instructions retired by
each start or continuation using the difference in `vu1Stats.instructions` across that call.

| Program | Full hash | Length in instructions | Start PCs | Instructions executed | Share |
|---|---|---:|---|---:|---:|
| Maps | `07129C16` | 1376 | 0, 2 | 288,209,226 | 44.34% |
| Characters | `55B7D4EC` | 412 | 0, 2, 4, 6, 8, 10, 12, 14, 16 | 361,729,146 | 55.66% |

MSCNT resumes the preceding program. It accounts for 278,969,850 and 361,506,498 instructions respectively,
already included in the totals. Each probe's sum agrees with the renderer report. These are shares of
649,938,372 VU1 instructions in sparse captures on macOS ARM64, not CPU time. The sample covers 53 events,
17 field menu cases including all seven Sphere Grids, four Blitzball menus, a league match in event 62 and
four effect sequences in encounter 39387315. The separate inventory counts requests before sparse rendering
skips execution. It does not contribute to these percentages.

The wider PAL survey recorded the same two uploads. Encounter 38207488 added character starts at
12, 14 and 16 outside the instruction sample. Across all 862 battle labels, 798 probes ran, 59 did
not become ready and five stopped on missing models, as in `tests/scenes_known.txt`. Only requests
before a stop were counted. The survey also covered the seven Sphere Grids, Blitzball menus and play,
and all 714 effect numbers in encounter 39387315, retrying interrupted groups individually. 584 effects
started and 130 had no file. Starting an effect does not establish that it ends in this formation.
These counts describe observed paths. In particular, character PC 18 exists in the program but was
not requested in this survey.

## Rules

- The game can be played after every step. Each step replaces one thing and leaves the old way selectable until the new one has passed.
- The old renderer at 1x is the reference for pictures, and the log of `--state-every` for the course of the game. The logic never depends on drawing.
- A part is removed when nothing uses it, not before, and then completely.
- A file whose structure changes belongs to the port from then on: it is listed in `PORT_OWNED`, and later imports of the decomp leave it
  alone. Corrections found there are carried over by hand.
- What the decomp generates (`port/overlays`) changes only through its generator.

## Steps

### 0. Safety net

1. `tests/pictures.py`: the survey of 320 events, the effects, menus, Blitzball, Sphere Grid and movies, compared between two renderers or programs by
   measured difference, with a sheet of the worst.
2. Count the microprograms in what the survey above left out: the other effects, Blitzball, Sphere Grid, all battles.
3. Go on with the story test behind the S.S. Liki, up to the end credits. This runs beside all other steps.

*Done when one command says which pictures a change has altered.*

### 1. Geometry without VU1

1. Read both microprograms and describe them: input, light, fog, clipping, output.
2. Write them in C as functions of meshes, matrices and lights. Maps first (`yirender_174FF8.c`), then characters (`Ch_CreateVu1Packet`).
   Their triangles still go to the present rasterizer, so results can be compared vertex by vertex with `--vu1 check`.
3. Call them from the game directly, without packets: `drawMesh(mesh, material, matrices, lights)` in a new `port/include/draw.h`.

*Done when `vu1.c` and `vu1_blocks.c` are deleted.*

On macOS ARM64, encounter 38207488 took 15.45 CPU seconds with the block interpreter
at `3c0b2662` and 13.53 with direct geometry, down 12.4%. These are medians of three
alternating pairs with other tests running, including startup. Both used the same lodge save,
clock, inputs and `--renderer soft --sound null --render-from 2550 --vsyncs 2850 --check-heap`.
All six runs drew 424,169 primitives and matched at all 58 samples of `--state-every 50`
excluding the address-dependent `ee` and `scratch` fields.

### 2. Textures and materials with a name

1. A texture is an object with a source (file on the disc, index), size, format and palette, not a place in the GS's memory.
2. The uploads of maps, characters, effects and menus create such objects. Animated palettes and swapped pictures become properties of them.
3. The GPU samples them directly. That removes the repeated copying.

*Done when every texture of a scene can be listed with its source, and only pictures made by drawing come from the GS's memory.*

Use [the material inventory](RENDERER.md#material-inventory) to list a scene. Across 1,017
lists in the picture survey, 39,065 bindings named 38,808 image sources, 257 targets and
38,799 palettes. A separate continuous survey of 320 events and 30 battles recorded
13,318 bindings. Neither survey reported an unknown source. These are counts of bindings
at the base of each level. The individual uploads of a mixed atlas can have other sources.

In the same battle and time window as step 1 with `--renderer gs`, the median CPU cost of
three alternating pairs fell from 4.186 seconds at `289f4b9f` to 1.806 seconds with host
images (56.8%). All six runs matched at 58 samples and drew 424,169 primitives. The GPU
requested none of the 30,912 deferred pages in this interval. The CPU still restored 30,086
of 152,951 pages including startup. Transfers, the software reference and render targets
still use packed pixels. The last revision with both upload paths is `4ae829d5`.

### 3. A renderer of its own

1. Vertex and fragment shaders on SDL's GPU interface with real colour and depth targets, in any resolution and with anti-aliasing.
2. Camera and projection belong to the renderer. Wide screens become a wider camera, and `ffxWide` leaves the game code.
3. Passes over the screen (blur, distortion, fades, reflections, screen textures) become named passes. This is the hardest part: each depends on
   details of the GS. Until one is translated, it keeps the old way.
4. Windows, texts and icons through a 2D interface with anchors (left, middle, right), so that they need no squeezing in `gif.c`.
5. Movies as pictures decoded into a texture.

*Done when `vif.c`, `gif.c`, the GS memory and the compute shaders are used by nothing. They move to the tests or go.*

### 4. Files, then mods

1. One function through which all files are read, by name and with a kind (map, model, texture, sound, text).
2. A folder `mods/` in front of the disc. Order: textures, wider painted backgrounds, additional geometry, models, texts.

*Done when a replaced texture and an added wall in event 60 work without a change of the program.*

### 5. Sound of its own

1. List the commands that the game sends to the driver and what they do, with the present driver as the reference.
2. Sequencer, sound effects and streams in C at the level of those commands. Keep the voices of `spu2.c` (ADPCM, envelopes, reverb), which are right already.
3. Compare the recordings of both with `--wav`. The status words must match in time, because scripts wait for them.

*Done when `iop.c` is deleted.* This step depends on no other one.

### 6. Pictures independent of the logic

1. Find everything that counts vertical blanks. The logic keeps its rate, so battles and scripts stay the same.
2. The renderer keeps the last two states of cameras, bones and objects and draws between them, at the rate of the screen. Cuts are marked, not blended.

*Done when movement is smooth at 120 Hz and the state log is the same as before.* Needs steps 1 and 3.

### 7. Memory and structures

Module by module, from the edge inwards: files are converted to host structures when they are read; then fixed work buffers get names; then
the heaps leave the image. Sizes by number of macro uses: `op`, `particle`, `rc`, `chr`, `yi`. The effects come last or stay: their structures are
the format of the disc's files, and 32-bit words in them do no harm behind a clear border.

*Done when only the effects and the loaders know `ffxImage`.*

### 8. What a player expects

Installer or app package per system, tested controllers, languages of the disc, saves import and export, crash reports, tests on real Windows and
Linux computers.

## Order

    0 ──> 1 ──> 2 ──> 3 ──> 4 (mods)
                      └───> 6
    5 beside them, any time
    7 follows each module that 1 to 3 have opened
    8 grows along; the story test runs all the time

## What can go wrong

| Risk | Answer |
|---|---|
| Effects rely on details of the GS (alpha in the frame buffer, reading what is being drawn) | the old way stays per pass until the new picture passes |
| A microprogram that nobody has counted yet | step 0.2 before step 1 |
| Refactoring makes merges from the decomp hard | `PORT_OWNED` |
| Two renderers for a long time | each step ends with something deleted |
