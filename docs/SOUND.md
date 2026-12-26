# Sound

A window plays sound by default. A run without a window uses the silent driver unless it writes a wave file.
`--sound iop` or `--sound null` overrides `FFX_SOUND` and both defaults.

    build/ffx --disc PATH --window
    build/ffx --disc PATH --sound iop --trace-sound 52500 --pad tests/new_game.pad --clock 20260101120000 --vsyncs 54000
    build/ffx --disc PATH --wav capture.wav --clock 20260101120000 --vsyncs 3000

The last command needs no SDL. The file is stereo PCM, signed 16-bit little endian at 48000 Hz. Use a new path.
The program replaces the file and finishes its RIFF header on normal exit. Keep captures below 4 GiB.
With `--sound null` there is no file.

## From the game to the speakers

1. The game in `src/game/sqs` sends command packets and standby requests to servers 0x1000 and 0x1001.
   `port/platform/sif.c` remembers asynchronous calls. It checks for a reply at a vertical blank or when the game polls.
   Only then does it call the completion function. Transfers to the IO processor copy the bytes at once.
2. On first use `port/sound/iop.c` loads LIBSD.IRX and IOPSOUND.IRX from the user's disc. It relocates and links the
   modules in 2 MiB of RAM and interprets their R3000A instructions. The kernel, disc reads, timers, interrupts, thread
   scheduling and library calls needed by these modules are host functions. This is a subset of the IO processor.
   A missing module is logged and disables sound.
3. The driver transfers 16 status words back to the game. Scripts use them to wait for speech and other streams.
   `--trace-sound N` logs RPCs, command words and changes in status from vertical blank N. It omits the changing clocks.
   For instance, word 6 at offset 0x18 is the voice playback flag. A stop request (0x32) can end a line early.
4. `port/sound/spu2.c` mixes 24 voices on each of two cores, with ADPCM decoding, pitch, envelopes, noise, reverb and
   direct input by DMA. Addresses in its registers count halfwords. Core 1 mixes in core 0 and produces the stereo output.
5. `port/sound/sound.c` advances the driver and mixer together. Each PAL vertical blank accounts for 960 stereo frames.
   A blocking call can use some of this time in advance. The next vertical blank accounts for those frames only once.
   Neither a wave file nor a slow display changes the driver's clock.

With a window, `port/sdl/audio.c` queues samples on the main thread. The display waits a little longer when the queue
grows and a little less when it shrinks. The target before each write is 100 ms. Normally the clock correction
stays within 1% of a field. Above 140 ms, the pacer also spreads the excess over eight fields to accommodate
slower devices. At the 200 ms limit, real-time playback allows one wait of up to 40 ms per stall
before discarding audio. A long pause such as first use of a GPU pipeline can still empty the queue.
If the queue empties the program inserts silence to refill it. Above 200 ms it skips new blocks, for example during fast
forward. The exit log counts empty queues observed at writes and skipped blocks. This measures the application queue,
not the latency or quality of the speakers.

## Checks and limits

    FFX_DISC=/absolute/path/to/disc.iso ctest --test-dir build -R '^smoke' --output-on-failure

Both runs use the same script, fixed clock, heap checks and story milestones. The IOP test also checks that the driver
started. The silent driver clears status every vertical blank, so dialogue and the first battle can start at different times.
Compare runs with the same backend when checking timing.

The four interpolation taps use the 512 coefficients in `spu2.c`. They were calculated from the
[windowed sinc formula](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/SPU2/interpolate_table.h)
and compared with the [hardware table](https://github.com/psx-spx/psx-spx.github.io/blob/stable/docs/soundprocessingunitspu.md).
Each core watches the shared RAM for its IRQA address. The matching bit in
[IRQINFO](https://akuhak.github.io/ps2sdk-doxy/iop/spu2regs_8h.html) stays set until the driver disables that interrupt.
Auto DMA uses the [input buffers in RAM](https://github.com/PCSX2/pcsx2/blob/master/pcsx2/SPU2/Dma.cpp).
Ordinary DMA copies immediately and signals completion later. Transfer and interrupt timing are approximate.

The disc-free `spu2` test checks the IRQ latch and several memory paths. The tests do not compare the mix with a console recording.

## The wait after the highway battle

In `src/game/atel/atel_12C788.c`, 00d5 waits for the disc, sound system, movie and bind mask before
queuing standby. 00d6 counts a delay from `SndCalcVoiceWait` or the script. 00d8 tests for playback and
00d9 completes when `SndGetStreamState` is zero. This includes the shout and stream busy flags.
`SndStatusUpdate` and `SndSqsVagStreamingPlayState` in `snd_2D5B90.c` keep the current and pending
voice status across updates. `iVoicePlayStatus` in `sqs_251178.c` reads driver word 6.

On the PAL highway replay, command 0x34 identifies the start sector and 0x35 starts playback.
For each of the 19 mono VS streams through the dive the first sector gives the sector count and
pitch at byte offsets 12 and 16. Each 2048-byte sector has a 32-byte header and 126 ADPCM blocks of
28 samples. All 19 use pitch 4096, giving 126 × 28 / 960 = 3.675 fields per sector. For example,
sector 0x19C4 has 24 sectors (88.2 fields). Word 6 was active from field 2935 to 3023, and 00d9
finished at 3028. All 15 uninterrupted lines differed by less than one field from the disc length,
with 4–5 more fields before 00d9 finished. Four battle messages closed on input in
`Native_70a9_btlmeswait_voice_Poll`. For sectors 0x4BB81, 0x4BB9D, 0x4BBB7 and 0x4BBC4, command
0x32 stopped playback after 60, 58, 34 and 62 fields respectively, and word 6 cleared one field
after the request.

With the fixed clock the highway reload reaches event 384 at field 14886 without sound and
15008 with voices. The original EE wrapper at 0x113480 forwards the mode in a0 to CdReadSync.
The script calls it with 1 to poll. Losing that argument could turn the poll into a blocking
read and delay the voiced event by 96 fields on arm64. The shared voiced replay now starts
swimming at 18062 and reaches map 30 at 20519. The silent replay starts swimming at 17700.

The transfer of wave 1145 extends into the next heap header. Its final word includes the
call site of the actor allocation in MsAtelSetUp. Recording the PAL address there keeps the
same bytes in IOP and SPU2 RAM across host builds.

## Missing effect in the first underwater fight

The PAL driver reports `Se Data is not Entry. (se008028.sep)` four times on the highway reload route.
At the transition to battle on map 32 the event table supplies only 50056 to the eight-word keep list.
The original EE routine at 0x1397f0 passes that list to `SndSepClearMask` at 0x1399b0.
The driver discards 8028 even though an effect later requests it. Replaying the PAL instructions
with the same 62 table entries gives the same RPC as the port. The driver warning remains visible.
