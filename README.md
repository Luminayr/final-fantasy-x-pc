# Final Fantasy X PC port

A native port of Final Fantasy X (PS2, PAL) built from the
[decompilation](https://github.com/khasinski/final-fantasy-x-decomp). Targets: macOS arm64, Linux arm64 and x86-64, Windows x86-64.

**Status: the game code compiles, nothing runs yet.** The repository holds no game data. The port will read everything from the
user's own copy of the game.

## Build

    cmake -B build -G Ninja -DCMAKE_C_COMPILER=clang
    cmake --build build
    python3 tools/link_report.py build ../final-fantasy-x-decomp      # what is still missing for a program

## Branches

- `decomp` is a generated copy of the decompiled sources. Do not edit it.
- `main` is the port. It merges `decomp`.

To take over new work from the decomp:

    git switch decomp
    python3 tools/import_decomp.py ../final-fantasy-x-decomp && git add -A && git commit -m "Import decomp"
    git switch main && git merge decomp

`tools/import_decomp.py` leaves out what only serves the matching PS2 build: register pins, empty asm statements and EE assembly.
`UPSTREAM` names the imported commit. Fixes that are also right for the PS2 build belong in the decomp.

## Layout

| Path | Content |
|---|---|
| `src/game`, `include`, `overlays` | from the decomp, changed where the port needs it |
| `port` | code of the port: platform, renderer, sound, files |
| `docs/PORTABILITY.md` | what the original code expects from the PS2 |

## State of the program

`tools/link_report.py` on macOS arm64:

| Missing | Meaning |
|---|---|
| data | tables, strings and variables. The decomp takes them from the original executable, so the port has to read them from the user's copy, with 32-bit pointers inside |
| sdk | PS2 libraries: threads, interrupts, CD, pads, memory card, sound processor |
| game | functions in the three files with GNU nested functions, and a few overlay entries |

Known places where compiling is not enough (clang warnings on `src/game`): functions used without a prototype
(`-Wimplicit-function-declaration`), values that the original left in a register (`-Wreturn-type`, `-Wreturn-mismatch`, `-Wuninitialized`).
