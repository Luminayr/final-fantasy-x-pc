# Portability notes

This repository builds the original PS2 executable. The code also stays readable for other compilers, so that a port to a
64-bit little-endian host can start from it. This page lists what already works, and what a port still has to replace.

## Checks

| Tool | What it shows |
|---|---|
| `tools/portcheck.py [--list] [--target T] [PATH]` | whether clang accepts each file for macOS arm64, Linux arm64 and x86-64, and Windows x86-64; `asm` counts files with EE assembly, inline or handwritten, `other` those with other errors; `--list` shows each place |
| `tools/portcheck.py --calls [--list] [PATH]` | calls without a prototype, declarations that disagree with the definition, missing return values and variables that are read before they are set; for `src` only. It should be 0; on 25 December 2026 it was 17, see below |
| `tools/lp64check.py [--list] [PATH]` | conversions between pointers and 32-bit integers |
| `tests/test_vu0_helpers.py` | the C versions of the VU0 helpers against the assembly |
| `tests/test_handwritten.py` | the C versions of the handwritten functions against the original; needs `asm/` from `make split` |

These tools check syntax and types only. The sections below are about code that passes and still fails on a host.

## Conventions

- `uptr` and `sptr` (`include/common.h`) are integers as wide as a pointer: 32 bits on the EE. Use them for a value that can be an address.
- `long` is 64 bits on the EE and on Linux and macOS, but 32 bits on Windows. Use `s64` and `u64`.
- A 32-bit word in a file or in a hardware packet that holds an address stays `u32`. Access it with `DISC_PTR`, `DISC_ADDR` and
  the other macros of `include/ffx/disc_ptr.h`.
- Variadic functions use `include/ffx/varargs.h`.
- VU0 and MMI code belongs in named helpers with a C version, see [VU0.md](VU0.md).
- `EE_PROTO`, `EE_ONLY`, `HOST_ONLY` and `NO_RESULT` (`include/common.h`) mark calls and results that only fit the EE, see below.
- An `__asm__("" : "=r"(x) : "0"(y))` that copies y to x does nothing once a port drops the empty statements. Write `HOST_ONLY(x = y;)` before it.
- `#if defined(_R5900) || defined(__R5900__)` selects the EE version.

## Compiler options

The original compiler is older than most rules that a compiler of today relies on. Use these options of clang and gcc:

| Option | Why |
|---|---|
| `-fno-strict-aliasing` | the code reads and writes the same memory through several types: two halfwords as one word, vectors as 64 or 128 bits |
| `-fwrapv` | hash and random functions multiply and shift `int` values until they overflow (`MsRndClock`, `brnd`) |
| `-fsigned-char` | `char` has a sign on the EE; on Linux arm64 it has none |
| `-ffp-contract=off` | keeps a multiplication and an addition as two operations, as in the tests of the VU0 helpers |

A symbol name in `__asm__("name")` behind a declaration is a second C name for the same object. macOS puts an underscore in front of C
names but not in front of these, so a port to macOS has to add it. Windows x86-64 and Linux do not need that.

`overlays/update_ribbon_battle_scene.inc.c` names its variables by their EE address (`D_01B00E00`). Some of these names are parts of
another variable, as their comments say (`g_above_caster_pos_v` is `g_above_caster_pos.v`), so a port must not give them their own memory.

## Data that is relocated in place

These structures come from the disc. The game adds the load address to their offsets and stores the result in the same 32-bit
word. A host must load them below 4 GB, keep the offsets and add the base on access, or convert them while loading.

| Area | Structures |
|---|---|
| Characters | `RelTop`, `ChrHdr`, `ChrVmRes`, `ChrVmHdr`, `ChrVmRec`, `MotionTblOld1`, `MotionTblOld2`, `ChrBoneRemap`, `ParamTbl`, `ChrNormEntry`, `ChrSlotData`, `ChrModelPart`, `ChrParamSub`, `ChrPaletteSource`, `ChrTextureImage`, `TexAnimHeader`, `CbArcHdr` |
| Effects | `Oef2Hdr` and its tables, `Oef2Texture`, `Oef2Clut`, `Oef2SoundCue` |
| Particles | `PppPdt`, `FpPdtTbl`, `HeapCfg`, `T6_PrDef`, `T6_PrEnt`, `T6_LtRes`, `T6_LtGrp`, the callback, class, part and animation tables |
| Maps and menus | `GuideSrc`, `GuideGrp`, the macro dictionary (`MacroDic_Load`) |

Offsets only, never relocated: `OmdH`, `ShapeAnimation`, `OppAnmBlk`, `RcModelHdr`, `MenuSceneBank`, the `g_SaMenuData` file, the CD file tables.

## Code that depends on the EE

**Fixed memory.** Work buffers at literal addresses between `0x01D00000` and `0x01FFFFFF`, mostly in `menu/tk`, `menu/to`, `abm` and
`op/opu`, for example `SYS_TBL` at `0x01D57300`. The scratchpad at `0x70000000`. DMA, GS, GIF and timer registers from `0x10000000`.

**Address tests.** Comparisons with `0xFFFFF`, `0x1AFFFFF`, `0x1B00000`, `0x1EFFFFF`, `0x1F00000`, `0x1FFFFFF` or `0x2000000` ask whether a word
is still an offset or already an address, or whether a pointer is in the executable, in an overlay or in main memory. The texture
animation code has similar range checks.

**Packets.** DMA tags hold addresses: `OpChain10`, `OpBucket10`, `OpClutTransfer`, and `SqsStraightStreamingDataSend`, which writes one into its
buffer. A host renderer replaces these packets.

**Layouts with 4-byte pointers.**
- `mem.c` places a 16-byte header before each block. The segments of `op_malloc` (`OpHeapSeg` in `op_2931B0.c`) hold two pointers.
- The movie work area is seen through several partial structures and raw offsets, for example `g_MovieStrWork + 0x50764` in `MovieViewer_PlayLoop`.
- Raw offsets into structures with pointers: `t + 0x54` in `yi_180B70.c`, `p + 0x110` in `rcbgScene.c`, `+0x410` and `+0x470` into `Chr`.
- `opu_mdc_break` reads a pointer from `a8.w`.
- `op_oef2_a_set` stores native pointers in tables that came from the disc.
- VU0 assembly in the model drawers uses fixed offsets into `ModelRenderScratch`.
- `P1MdSpr`, `P1MdSprTex`, `P1MdSprExt` (`overlays/p1_md_vu0.h`) and `ModelRenderScratch` describe the same scratchpad block. Their
  layouts differ once pointers have 8 bytes, so the p1 model renderers need one common type.
- Overlay code steps through structures by constants, such as `idx * 0x30`, `<< 8` or `* 0x150`. The port therefore keeps the PS2 layout in
  the memory of overlays and in the structures of the game that they share: [OVERLAYS.md](OVERLAYS.md).

**Vectors on the stack.** Many functions write a whole quadword to a vector. The EE compiler gives every array and every variable whose
address is taken a slot of 16 bytes, so `float v[3]`, or even `float value`, is large enough there and too small elsewhere. Such a local
needs four elements. This is not true for members of structures: there a fourth element moves everything behind it.

**No NaN, no infinity.** On the EE, 0 times anything is 0. The game leaves the w of vectors unset and multiplies it by 0. The C versions
of the VU0 helpers do the same; plain C expressions do not.

**Leftover values.** Halves of unions, w components and return values that nobody set hold what was there before. The game's course must
not depend on them. To test it, build once with `-ftrivial-auto-var-init=zero` and once with `=pattern`, run both with the same pad
script and `--clock`, and compare the logs. `tools/compare_builds.py` finds the source file that makes the difference.

**Overlay addresses.** The overlays use symbols, but resident code has the load address `0x01B00000` as a number: `ms_1CCC10.c` and `ms_1CE8E0.c`
for the effects, `movie_157798.c`, `tk_242040.c`, `opu_2A43D8.c`, `op_2967E8.c` and `mem.c` for work memory there or for tests, and
`rcef_19FC00.c` for a debug pointer at `0x01B0003C`. The port reads overlays to that place in `ffxImage`. All battle overlays load at that address, and many define functions with the same
name, so each one needs its own scope; see "Names" in
[OVERLAYS.md](OVERLAYS.md).

**Values that lose the upper half.** ATEL variables and registers (`intRegs`) are 32-bit, so a script that saves an address there cuts it.
`OmdH.va` and `OmdH.na` are 32-bit distances. `opu_2A6FE8.c` sets them to vertices and normals outside of the model (`omdOffsetTo`), so a host
must keep characters and model copies within 2 GB of each other; otherwise it stops there.

**Calls that only work with the EE calling convention.** The original calls many functions without a prototype or through a wrong one, and
some functions leave their result in `$v0` by chance. Nearly every function now has a prototype that agrees with its definition;
`portcheck.py --calls --list` shows the others, mostly `memcpy`-like functions of newlib that game code declares with an `int` size.
Where the machine code needs the old form, the EE gets it from a macro and other compilers use the prototype:

| Macro | Use |
|---|---|
| `EE_PROTO(type, f)(...)` | a call that reserves an unused result, passes a `float` as `double` or an integer in place of a `float`, or must not become a jump |
| `EE_ONLY(...)`, `HOST_ONLY(...)` | an argument too many or too few in the original, and values that the original only has in a register |
| `NO_RESULT` | the end of a function that is compiled as `int`, but returns nothing that a caller uses |
| `LIBC_SIZE(type)` | a length in a declaration of a C library function: `type` on the EE, `size_t` elsewhere |

**Handwritten assembly.** `INCLUDE_HASM` functions were assembly in the original. Those of `src/game` have a C version in the `#else` branch
next to the include, or in a header `*_c.h` beside the file. `portcheck.py --list` shows a function without one as `asm function`.
The task switch and the printf hook need the host, see below.

**GNU nested functions**, which clang does not support: five in `ke_2803C0.c`, one each in `particle_28FDD8.c` and `ppp_289808.c`. Their bodies
are macros. Other compilers use these as blocks, only the EE build defines the functions.

## Host hooks

`include/ffx/host_hooks.h` declares what a port has to supply for assembly that has no portable C version.

**Tasks.** Loader and movie code runs in cooperative tasks: `task_create_asm` fills a slot, `task_run_asm` runs each task whose delay is over
until it calls `task_wait(n)` or returns. The original saves all callee-saved and FPU registers with `$sp`, `$gp` and `$ra` in the slot,
loads those of the other side, and jumps. `task_entry_asm` is the return address of a new task and frees its slot.
In C the slots, delays and priorities work as before (`src/game/sa/sa_task_c.h`), and the host only switches:

| Hook | Must do |
|---|---|
| `saHostTaskStart(task)` | create a suspended coroutine with the body `saTaskBody(task)`; replace one that the slot still has |
| `saHostTaskResume(task)` | run it until it yields or its body returns |
| `saHostTaskYield(task)` | called inside the task: go back to `saHostTaskResume`, return at the next resume |

Fibers, `ucontext`, or threads that hand over to each other are enough. Only one task may run at a time. The 0x1000 bytes of stack
in `SaTask` are for the EE; give a coroutine 256 KB or more, because `SaCallOnStack`, which ran its callback on a larger stack
(up to 0x10000 bytes), is a plain call in C.

**printf.** `printf_hook_set` overwrites the first two instructions of the library's `printf` with a jump to the hook and
moves the originals to `printf_unhooked`. In C it sets `g_SaPrintfHook`. The port's `printf` has to forward to that function if it
is set, and `saHostPrint(text)` prints without the hook.

**VU1.** `Sg_Vu0SetFbrst` waits for VU1 and then writes FBRST. In C both registers are dummies (`ffx/vu0_dev.h`), so it does nothing.

## Suspected bugs in the original

The code keeps this behaviour because it matches the binary. A port can fix it.

| Function | Problem |
|---|---|
| `op_spr_rev_alloc` | saves the old cursor, so the next call returns the same memory; no caller found |
| `SqsMusicDataSend` | its debug message reads from the wrong magic number as if it were an address |
| `Sg_IdFixupAndSet` | stores the distance instead of the new address in `base`, so a second call would relocate the data wrongly |
| `rcbgModelGetNormalsEnd` | returns the offset of the normals plus their size, without the address of the model |
| `FindRecordAt` | `g_SaMenuCurRecordOffset` never holds the offset of a record: it receives a list index minus an address in one path, and an address in another. No record is found, so after a fight in the Monster Arena (event 307) its menu starts again at the choice of the area |
| `opu_vran` | with flag 0x800 it never returns if y or z is not selected: two branches go back to themselves. The C version skips the component |
| `opu_vran` | seeds the random generator from z instead of w, so the next command starts with the number that w got |
| `opu_v_256` | the factors of vectors 0 and 1 are 0x100000, but the multiplication reads only the low halfword, which is 0 |
| `SaMovPackDecodedToU8` | packs twice the size of a macroblock; the rest overwrites the first reference block |
| `task_create_asm` | stops in an endless loop if no slot is free. The C version traps |
| overlay 09235 | passes the character number `g_RcefMainCaster` to `rcefBindEffDrawOff` and `rcefBindEffDrawOn`, which take a `Chr *` |
| overlays 09559, 09655, 09711, 09712 (Delta Attack) | `scene_targets_set_draw_situation` passes the character to a function that wants the actor, so it sets a byte in low memory instead of the character's |
| overlay 09088 (effect 44, which no command uses) | its table of particle operations has entries of 60 bytes instead of 40, so the game calls data |
| overlay 09230 (Blast Punch) | puts a particle's node into a list again without taking it out. With a short movement of the actor the list becomes a ring, and the effect hangs |
| `MsGetScreenData` | never writes its fifth argument |
| `MsScaleAboutPoint` | without a centre it uses a left-over VU register; the only caller passes a centre |
| `opus_get_bone_matrix` | clears the 16 bytes behind the matrix that it returns, if a bone and not a point is asked for |
| `pppDrawMdlInfDraw` | computes the lengths of all three axes, but uses the x length for y and z too |
| `EgoDttTail_visit` (`draw_point_fan.inc.c`; overlays 09086, 09196, 09577) | stores the depth of a spot as a float but reads it as an integer, so practically every spot lands in the last bucket of the ordering table |

In these the original uses a value that was never set or passed, so it depends on what is left in a register or on the stack. Hosts get the
value in the last column.

| Function | Problem | Hosts |
|---|---|---|
| `yiAssert` | uses `ap` before `va_start` | `va_start` first |
| `doom_miss_damage_update` (09232), `effect_wait_ready_gated` (09473), `timed_effect_ready_poll_motion` (09142, 09395, 09730) | return no value in one path; `$v0` holds an address or a counter, never 0, so the timeline entry goes on | 1 |
| `hellfire_effect_init` (09351, 09649) | calls `effect_targets_init_battle` without its argument, which is still in `$a0` | the argument |
| `effect_target_face_target` (09088) | calls `MsSetChrDirTarget` without its last argument | 0 |
| `TkMenuDrawMain` | reads 32 bits of coordinates of which only 16 were written | the 16 bits |
| `read_err_disp_check` | returns no value when `g_CdReadErrDisp` is 0 | 0 |
| `op1_mdc_draw`, `op1_mdc_ref_nolight` | restore `localMatrix` from a stack slot that was never written | the old matrix |
| `TOGetChangeMacroAddress` | no text for the commands 0x14, 0x15 and 0x18 | null |
| `TkMenuExchangePlayerPos` | reads its second argument through an unset variable, which works because `$a1` still holds it | the argument |
| `opu_v_en_move`, command 0x9000 with flag 0x800 | the angle is not loaded | loaded as for 0x8000 |
| `ope_anmm` | writes through an unset pointer if the target has no draw selector 9 | no write |
| `opus_mdc_break_calc_draw`, paused | the number of living pieces is not counted, so the effect may count as finished | not finished |
| `opus_motion_set` | the number of frames is not set if the character has no handle, and in two paths the function returns no value | 0 |
| `yiCdReadFileAlloc` | passes a request with unset words; nothing reads them | 0 |
| `opus_prog_on_id` | returns a left-over register instead of the slot; the caller ignores it | the slot |
| `yiImage_ReadTim1File` | the palette size is not set if the file has no palette | 0 |
| `yiImage_GSmallocclut` | returns nothing after an overflow | the block |
| `yiImageTakeLastPage` | returns no value, but the caller tests it | 1 |
| `yiObjReadNB`, `yiTexReadNB`, `yiMapReadMaster`, `yiBattleObjReadNB` | return no value in some paths | 0 |
| `yiAnimDetach`, `yiAnimDetachAll` | store an unset time in the entry that they remove | 0 |
| `yiArc_readmem` | has no result, but a caller tests it | result of `yiMapFileRead`, or the format |
| `Native_c00b_LoadBtlFieldParticle`, `Native_c00c_LoadFieldParticle` | return a left-over -1 | -1 |
| `TOBtlDrawStatusWin` | draws the maximum HP and MP without the colour argument | the colour of the entry |
| `opu_jump_etc2`, command 0x3000 | calls `opus_get_chr_status_index` without its last two arguments | 0, 0 |
| `opu_v_en`, `opu_matrix_chara` | call `opus_chara_center_check` without its second argument | `inBattle`, 1 |
| `Native_4038_MemDump`, `user_aligned_malloc` | call `Sg_MemDump` without an argument | heap 0 |
| `Sg_MapInitAll` | calls `Sg_RegGetValue` without the default, which entry 9 does not use | 0 |
| `sceDevVu0PutCnd` | calls `sceDevVu0CheckBusy` without its argument | the buffer |
| `Sg_MainLoop`, `TkMenuDrawMain` | call `Sg_MainDebug` and `TkMenuGetTime` without an argument | 0 |
| `abmap_spline_get_near_point` | calls two spline functions without arguments; no caller found | see `abmap_256098.c` |

Arguments of the wrong type:

| Caller | Problem |
|---|---|
| `yiPalette_Update`, mode 4 | passes doubles to the `int` parameters of `op_map_hsv`, which reads their low words |
| `Sg_EventjumpInit` | passes the integer 1000000 to `Sg_SetSuimen(float)`, so the water level is what is left in `$f12` |
| several callers of `Sg_SetSuimen`, `Ch_SetHiju`, `Sg_PLightSetAttenuation`, `opus_set_chr_dirf`, `TkMtCalcSpline*` | pass a `double` for a `float`. It works because `$f12` still holds the `float` that was converted |
| `MovieEndMessageAndCamera` | calls `MsSetCameraMatrix` with six integers, but the first parameter is a `float` |
