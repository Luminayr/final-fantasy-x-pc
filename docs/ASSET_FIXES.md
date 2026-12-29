# Asset-Level Visual Limitations in Widescreen & High Resolution

This document lists visual issues observed in 21:9 / 4x-upscaled gameplay that originate from the original PS2 game assets (textures, bitmap fonts, and 4:3-culled 3D geometry) rather than port or renderer bugs. Fixing these requires asset/mod replacements via `--mods` rather than code changes.

> **Pre-rendered 2D backgrounds & outpainting**: Already tracked separately on branch `feat/widescreen-bg-mod` (`CODEX_REPORT.md`). Those 2D interior/hybrid background extensions are not duplicated here.

---

| # | Asset | Priority |
|---|---|---|
| 1 | Subtitle font | high: visible in almost every scene |
| 2 | Zanarkand overlook: backdrop texture and end of the cliff | medium |
| 3 | Thunder Plains ground | low |
| 4 | Calm Lands grass (mipmaps in the renderer first) | low |
| 5 | Fur of the dog in Luca | low |

The files and texture addresses on the disc have not been identified yet.

---

## 1. Pixelated Dialogue / Subtitle Font (`2.png`, `4.png`, `5.png`)

- **What is visible**: Dialogue text and subtitles show blocky/pixelated edges at 3440×1440 (`4x` internal resolution).
- **Cause**: The original PS2 font atlas is a fixed low-resolution indexed bitmap drawn in `512×416` logical screen space. Even at `4x` internal scale, each glyph comes from the original PS2 texel grid.
- **Asset fix**: Replace the font texture pages via an HD font texture pack under `--mods` (the port's texture replacement pipeline already supports HD RGBA overrides via `port/graphics/texture.c`).

## 2. Zanarkand Overlook Low-Res Skyline & Cut-Off Cliff (`9.png`, `event: 368`)

- **What is visible**:
  1. The distant Zanarkand city skyline is blurry/low-resolution compared to the foreground rock and characters.
  2. In 21:9 the foreground cliff ends in a vertical cut at the bottom, a little right of the middle of the picture.
- **Cause**:
  1. The distant skyline is an original low-resolution PS2 backdrop/skybox texture.
  2. The 3D cliff mesh was authored strictly for the 4:3 camera frustum and the wide picture shows where it ends. This is a conclusion from the screenshot; the mesh itself has not been inspected.
- **Asset fix**:
  1. Upscale/replace the backdrop texture via `--mods`.
  2. Extending the cliff requires editing the map's 3D geometry (map mesh mod).

## 3. Thunder Plains Ground Seams (`3.png`, `event: 140`)

- **What is visible**: Faint polygonal/linear seams across the muddy ground mesh in Thunder Plains.
- **Cause**: Verified identically across all three renderers (`hw`, `gs`, and `soft`). These are original PS2 terrain mesh vertex-color / UV tile boundaries authored in the map data.
- **Asset fix**: Smoothing or blending the terrain UV/texture tiles would require modified map assets/textures.

## 4. Calm Lands Distant Grass Graininess, partly a renderer issue (`7.png`, `event: 223`)

- **What is visible**: High-frequency grain/sparkle across the distant green valley floor in Calm Lands.
- **Cause**: Combination of (a) the original high-contrast tiled PS2 grass texture repeated many times across the valley, (b) `hw` renderer uploading cached textures with `num_levels = 1` (no hardware mipmaps), and (c) user post-processing (`sharpen = 2` Medium CAS + `colorGrade = 2` micro-contrast) accentuating the sub-pixel aliasing.
- **Fix**: Try mipmaps in the `hw` renderer first, which needs no asset change. Lowering CAS sharpening to `Off` or `Subtle` reduces the grain immediately; higher-resolution grass terrain textures via `--mods` (and future hardware mipmap generation in `port/sdl/hw_gpu.c` for non-atlas textures) address the underlying aliasing.

## 5. Close-Up Fur / Hair Alpha-Test Stepping (`2.png`, dog ear)

- **What is visible**: Subtle blocky alpha-cutout edges near the translucent tip of the dog's floppy ear in the Luca cutscene close-up.
- **Cause**: The dog's ear uses a very low-resolution PS2 alpha-masked fur texture (`AFAIL=FB_ONLY` depth/color split against the transparent fountain water behind it). When magnified close to the camera at 3440×1440, individual PS2 alpha texels span ~12–16 screen pixels.
- **Asset fix**: Higher-resolution character/NPC fur textures via `--mods`.
