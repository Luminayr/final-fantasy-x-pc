# The platform layer

`ffx` is the game's own code with the PS2 around it replaced by `port/platform` and `port/libm`. It runs the game's `main`
(`Sg_Main`) and its main loop. Nothing is drawn and nothing is heard yet: see "Stubs".

## Running it

    build/ffx --disc PATH --pad SCRIPT --clock 20260101120000 --vsyncs 6000

| Option | Variable | Meaning |
|---|---|---|
| `--disc PATH` | `FFX_DISC` | disc image, or a folder that contains one |
| `--exe PATH` | `FFX_EXE` | the executable `SCES_504.90`, if it is not to come from the disc |
| `--card PATH` | `FFX_CARD` | folder that serves as the memory card in slot 1; without it there is no card |
| `--pad PATH` | `FFX_PAD` | script with button presses; without it nothing is pressed |
| `--clock TIME` | | fixed date and time. The game seeds its random numbers from the clock |
| `--frames N`, `--vsyncs N` | | stop after so many swaps of the display buffer, or vertical blanks |
| `--check-heap` | | walk the main heap at every vertical blank and stop when it is broken |
| `--effects LIST` and others | | run effects outside the story; see [OVERLAYS.md](OVERLAYS.md) |
| `--lose-battle` | | the party dies at `--effect-start` |
| `--hang SECONDS` | | abort with a report if no vertical blank happens for so long (30; 0: never) |

The log goes to standard error. Each line begins with the number of vertical blanks. It names the first use of every stub and
changes of the game's state: event, map, battle status, movie and menu mode, message windows, hit points in battle. When the
program stops, it prints the frame count, the characters, what the event scripts and threads wait for, and how often each stub
was called. A crash prints the frame and the call stack, and then takes the system's normal course.

### Pad scripts

One line per press: `first count word word ...`. From vertical blank `first`, for `count` of them, the buttons are held:
`CROSS CIRCLE SQUARE TRIANGLE UP DOWN LEFT RIGHT L1 L2 L3 R1 R2 R3 START SELECT`. `LX= LY= RX= RY=` set a stick (0 to 255,
centre 128). `EVERY=60 UNTIL=9000` repeats the press every 60 vertical blanks up to 9000. Lines may overlap. `#` begins a comment. `tests/new_game.pad` is an example.

With `--clock` and the same pad script, two runs of a program print the same log. If they do not, the game used a value that nobody
set or that depends on where the program was loaded; the log begins with that address. See "Leftover values" in
[PORTABILITY.md](PORTABILITY.md).

## Threads and time

The game expects threads with strict priorities, where a thread runs until it waits, and interrupts at the vertical blank.

- Each EE thread is a coroutine of the host (`host.h`; a pthread that hands over a token in `host_posix.c`, a fiber in
  `host_windows.c`). Exactly one runs. The scheduler in `kernel.c` picks the ready thread with the highest priority, and among
  equals the one that became ready first. The game's own tasks (`saHostTask*`) use the same coroutines.
- **Time is not the host's time.** A vertical blank happens only in `runVsync`: when all threads wait, in `sceGsSyncV`, after
  4096 calls of functions that code polls in a loop (`ffxPoll`), and in `ffxIdle`, which stands in the bodies of loops that poll
  memory. Within it, in this order: hardware, pads, sound driver, disc, the game's interrupt handlers.
- Interrupt handlers therefore never interrupt anything. Code that relied on being interrupted between two instructions would
  not work; none was found.
- The program runs as fast as it can. A backend that shows pictures has to slow it down in its `vsync` function.

A loop in game code that waits for memory to change needs `ffxIdle()` in its body, or the program hangs (and `--hang` reports it).

## Memory and registers

`ffxImage` holds the EE's memory from address 0 (48 MB, because a few structures lie above 32 MB); see `docs/DATA.md`. Heaps lie
inside it, so that 32-bit address words in packets and files can name them. `EE_ADDR(literal)` and `EE_INT(literal)`
(`port/include/ee_hw.h`) turn a literal address into a host pointer: RAM, the scratchpad (0x70000000, 16 KB) or a register.

Registers are plain memory. `ffxHardware(address)`, behind `EE_ADDR`, first settles what was started: a DMA channel whose start
bit is set, or an IPU command, is done and its status cleared before the program can look. Copies between the scratchpad and
memory are really made; the other transfers go to the backend.

Blocks in the heaps have headers of 32 bytes instead of 16, so sizes are rounded to 32.

## Backends

`port/include/backend.h` is the interface for a renderer (`FfxGraphics`) and a sound system (`FfxSound`). `null_backend.c`
implements both. The renderer gets every DMA transfer, the finished pieces of the VIF1 ring buffer (MFIFO), IPU commands and the
display registers. The sound system gets the calls to the sound driver on the IO processor (servers 0x1000 and 0x1001) and the
data sent there. A sound system must write the driver's 16 status words at every vertical blank, because scripts wait for them.

Packets still contain addresses that the game made with `(u32)(uptr)pointer`. On a 64-bit host these are cut and useless. A
renderer needs `DISC_ADDR(pointer)` there; every place has to be changed when its packet is first read.

## Files

- **Disc**: ISO 9660 image, read by sector or by name. A read is done at once and reported at the next vertical blank.
- **Memory card**: a folder. Every request succeeds at once; `sceMcSync` returns the result. Paths out of the folder are refused.
- **C library**: `libc.c`. The original algorithm is used where hosts could differ (`rand`, `qsort`); `port/libm` holds
  newlib's functions for sine, arc tangent, square root and so on, so that all hosts give the same results. Single precision on
  the EE has no infinity and no NaN; the port does not imitate this.
  The game calls these functions by their usual names. So that they neither replace the host's nor are replaced by them, the
  build puts `port/include/game_libc.h` before every file of the game: `rand` is `ffx_rand` there. A new function of the
  library needs a line in that header and in `game_libc_end.h`. `libc_host.c` has the part that uses the host's library.

## Functions written from the assembly

The decompilation has no C for these. They were read from the instructions and only tested by running the game:
`Ch_Model*Packet` (0x100108 to 0x1002F0, `chr_asm.c`).

## Stubs

Each logs its first call and is counted.

| Stub | Effect on the game |
|---|---|
| DMA to VIF0, VIF1, GIF; MFIFO | nothing is drawn |
| DMA from the GS, `sceGsExecStoreImage` | pictures read back from the screen are black |
| IPU commands and DMA | movies run for their full length, but every picture ends at once and is empty |
| sound driver, `sceSifSetDma` | nothing is heard. Every voice, piece of music and stream has ended at the next vertical blank, so scripts that wait for speech go on too early |
| effect overlays, only with `-DFFX_OVERLAYS=OFF` (`overlay.c`) | the stand-in reports "ready" and "ended" to the game; the effect's own logic does not happen. After a lost battle the game starts Game Over again and again, and does not go on. Normally all 584 overlays run their own code: [OVERLAYS.md](OVERLAYS.md) |
| hard disk, `host0:`, `fopen` | absent, as on a retail console without them |
| `sceMcFormat`, `sceMcSetFileInfo` | refused; dates and attributes are not kept |
| functions of the development kit (`devkit.c`) | return 0. Not on the disc |

Accepted without a log, because there is nothing behind them: restart and modules of the IO processor, vibration, cache
flushes, the handler for the power button.

## Tests

`python3 tests/smoke.py build/ffx` (also `ctest --test-dir build`) starts a new game with `tests/new_game.pad` and checks that the
program passes the known events in order: logos, title, Dream Zanarkand, stadium, highway, two battles, the scene after them. It
takes about a minute with an optimized build. `--short` stops in Dream Zanarkand. Without `FFX_DISC` it is skipped (exit code 77).

`tests/game_over.py` loses a battle, and `tests/effects.py` runs every effect overlay; see [OVERLAYS.md](OVERLAYS.md). The second takes
about a quarter of an hour.

## Not tested

Only macOS arm64 has been run. `host_windows.c` has never been compiled. Shifts such as `1L << 40` in game code are wrong
where `long` has 32 bits (Windows).
