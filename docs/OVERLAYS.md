# Effect overlays

Spells, overdrives, attacks of monsters, event effects and Game Over are 584 programs of their own on the disc (files 9044 to 9757,
group 0x11; effect number = file - 9044). The game reads one to `0x01B00000` and calls it through the table at its start
(`include/ffx/effect_overlay.h`). Their C files are in `overlays/`; the port compiles them into the program
(`FFX_OVERLAYS`, on by default) and still reads the file: it is the overlay's data.

| | |
|---|---|
| overlays | 584, of 46,784 to 3,800,800 bytes |
| C files | 3133, used in 38,522 places: a file is part of up to a few hundred overlays, at different addresses |
| code without C | 24 overlays have small functions that nothing calls (debug drawing, angle tables, getters). The one that is used, `func_01B00558` of 09357 (Flamethrower), was written from the instructions: `ovl_09357_port_0558.c` |
| data only in the file | all of it: scripts, models, textures, tables |

An overlay that is not compiled in gets the stand-in in `port/platform/overlay.c`, which reports "ready" and "ended" to the game. It logs
`effect overlay N is not part of this program` and is counted at the end of the log like every stub.

## Memory

An overlay's memory keeps the PS2 layout. Every pointer in a structure, an array or a variable of an overlay is a 32-bit word `EePtr` with the PS2
address; only what the original keeps in registers (parameters, local variables, results) is a host pointer. So the file needs no
conversion, no table says what a word is, and constant strides, unions and different views of one object stay right. Reading the file again
resets data and bss, as on the PS2.

`port/include/ee_ptr.h` has the operations: `EE_GET(type, word)`, `EE_PUT(pointer)`, `EE_STEP`. A word can name

- a place in `ffxImage`, where the EE's memory lies,
- a variable of the game with a place of its own, or a function, by its address in the executable,
- a function of the overlay in memory, by its address there.

Structures of the game that overlays read or write declare their pointers with `EE_PTR(type)` or `EE_FN(type)`, and game code uses `EE_GET` and
`EE_PUT` for them. This concerns the effect interpreter (opus), particles, models, tasks and the rcef effects. A few pointer
variables of the game are words for the same reason: `WORDS` in `tools/overlay_code.py`.

A word that points just behind an object can be ambiguous, because the next object begins there.

## Generated code

`tools/gen_overlays.py ../final-fantasy-x-decomp` writes `port/overlays` (about 28 MB). It needs libclang and the decomp's Docker image and takes
about two minutes; `--only 09357,09478` does some folders in a few seconds. **Do not edit `port/overlays`; edit `overlays/` and run the tool.** It
also has to run after a change of a structure or function of the game that overlays use. The build does not need it.

`tools/overlay_code.py` translates each C file by types, with libclang: declarations of pointers in memory, reads, writes, and casts between
pointers and numbers. It refuses what it cannot translate, and the tool lists calls that disagree with the game's prototypes; both
lists are empty now. `EE_ARGUMENT(x)` at the start of a function accepts a word in place of a pointer, because callbacks are called
through types that say `int`.

Where a file declares a function of the game with a pointer for a number, or the other way round, the call converts the argument. This matters
for the key of an effect (serial number, kind, fighter): from a fighter's 17th effect on it looks like an address of the executable. The test
always uses such a key.

`tools/overlay_units.py` reads from the decomp which file is at which address in which overlay, and what its symbols are there.

## Names

The same names exist in many overlays with other contents. Therefore

- each file is compiled once, with a prefix for its functions (`ovl_09125_o0_2050__EgoNode_visit`),
- what it takes from the overlay, data or functions, goes through pointers (`port/overlays/bind`). The loader sets them when the game has read the file
  (`ffxEffectOverlayRead`). Only one overlay is in memory at a time, so one set of pointers is enough,
- 337 files that are twice in one overlay with other symbols are compiled again (`port/overlays/copies`).

## Build time

With 6 jobs on an Apple M-series machine: everything about 60 s, the game without overlays 5 s, one overlay file under 2 s including the link.
A change in `port/include/ee_ptr.h` or a common structure rebuilds all overlay files. `-DFFX_OVERLAYS=OFF` leaves them out.

## Tests

`python3 tests/effects.py build/ffx` runs all effects one after the other in the second battle, outside the story, and reports which end, crash
or do not end. `python3 tests/game_over.py build/ffx` loses that battle and expects Game Over, and after a button the title.

The program does the work (`port/platform/effect_test.c`):

| Option | Meaning |
|---|---|
| `--effects LIST` | run these effects, for example `3,5-9` |
| `--effect-start N` | from this vertical blank on, if a battle runs |
| `--effect-time N` | an effect must end within so many vertical blanks (7200) |
| `--effect-actor N`, `--effect-targets BITS` | which fighter acts, and on whom |
| `--event-effects` | as effects of an event |
| `--lose-battle` | the party dies at `--effect-start` |

An effect is made for certain fighters, places and scripts, which are not there. So while an effect of the test runs

- fighters who are missing are replaced by those who are there, also when an effect looks for one by number or model, and for weapons,
- movements that the actor does not have last 45 frames, and movements end at fixed times,
- the marks in movements and the flags that an event script would set come at fixed times,
- everybody returns to the own place before the next effect,
- there are always two hits, and water stands at a fixed height.

If an effect does not end on an enemy, it is tried on the party, as that of a monster, on six targets, on itself, and as that of an event. "Ran to its
end" means: its own code decided that it is over. **It does not mean that it looks right**, because the test runs with the null renderer.

`tests/effects_known.txt` lists the effects that fail and why.

## Addresses on Windows

A callback can receive a 32-bit EE word or an ordinary pointer to a local argument. On x86-64 Windows even a
native stack address can fit in 32 bits. `EE_ARGUMENT` checks the current stack bounds before converting a low
address. When an overlay stores a pointer to a local object, the port gives it a window in the same way as other
native stack addresses. A later `EE_GET` can resolve the word on a different fiber.

## Two unusual effects

- No command uses 44. Its particle manager and 60-byte callback records predate the resident code.
  On load the port packs each record into 40 bytes and places the expanded manager in the space this frees.
  Its property event offsets start at the variable area of the object.
- The model subdivision in 582 (command 254) needs more heap space for the test actor than the script reserves.
  The port gives this effect a separate 4 MiB heap and keeps the packet and model addresses unchanged.

## Checks

    python3 tools/overlay_calls.py ../final-fantasy-x-decomp      # calls between overlay files that disagree with the function
    cmake -B build/asan -DCMAKE_BUILD_TYPE=RelWithDebInfo -DCMAKE_C_FLAGS=-fsanitize=address    # finds writes behind local variables

The second finds code that relies on the order of variables on the PS2's stack, such as an array of 64 bytes whose element 64 is the next
variable. Such code has a `HOST_ONLY` line that names the variable.
