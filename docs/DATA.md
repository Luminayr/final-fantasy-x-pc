# Data of the original executable

The game code names about 4300 variables and tables that live in the original executable. This repository has their names,
addresses and layouts, but not their contents. The program fills them at start from the user's copy of `SCES_504.90` (PAL):

    const char *error = ffxLoadExecutableFile(path);      /* port/include/ee_data.h; checks the SHA1 */

Nothing calls this yet, because the port has no `main`. It must run before any code of the game.

The conversion happens at run time and not in the build, so that a compiled program holds no game data either.

## Where a variable lives

| Class | Number | Storage |
|---|---|---|
| image | 3655 | its original address inside `ffxImage`, a block of 48 MB for the PS2 addresses from 0 |
| converted | 455 | its own, in `ffxObjects`, because it contains addresses and is larger on a 64-bit host |
| alias | 194 | a label inside a converted object: the place of that member in the host layout |
| found | 6 | converted, without a declaration: only a pointer of a known type leads there |
| refused | 0 | none; the link fails for a variable that cannot be converted safely |

A type without addresses has the same layout everywhere. In the image, such variables keep their distance from each other. So
labels inside other objects, conflicting declarations, tables of unknown length and `NAME+4` or `NAME.NON_MATCHING` need no
special treatment there. Only pages that are used cost memory. The image also has the work buffers that the code names by
address, such as `0x01D57300`.

## Addresses

- **Pointers and `uptr`** become host pointers: to a function, to a member of a converted object, or into the image. Values
  below `0x100000` stay numbers, and hardware addresses stay as they are (`g_SceDmaChannelTable`).
- **Disc words** (`DISC_WORD`, `u32`) keep the 32-bit PS2 address. `DISC_PTR` and `DISC_ADDR` translate with `ffxHostAddress` and
  `ffxEeAddress`. Loading an image below 4 GB is not possible on macOS arm64, where the first 4 GB cannot be mapped.
- A host pointer outside the image, the converted objects and the function table has no 32-bit address, and `DISC_ADDR` stops the
  program. So the game's heaps, and files that are relocated in place, must be in the image.
- `DISC_ADDR` also stops for the address of a member of a larger union that is not described by the union's first member with an
  address, if no other member starts there.
- A cast `(T *)word` without `DISC_PTR` is still wrong on a host.

## Tools

    python3 tools/gen_data.py DECOMP --report build/data_report.txt      # after an import or a changed declaration
    python3 tools/check_data.py BUILD_DIR DECOMP                         # after a build

Both need the original executable in `DECOMP/baserom`; `gen_data.py` needs libclang. A normal build needs neither.
`--scan FILE` keeps the parsed declarations; delete the file after a change of a declaration.

`gen_data.py` parses all sources for a 32-bit MIPS target and for the four hosts, and compares the layouts. It writes
`port/data/ee_symbols.S` (the symbols) and `port/data/ee_tables.c` (address, size and members of each converted object, and the
functions that tables name). It refuses a variable if two declarations disagree about a member, if a pointer leads nowhere, if
it leads to something of another type, or if a union with contents could be either an address or a number.
`tools/data_overrides.py` holds the decisions of a person: table lengths and types that the declarations do not give.
Every table without a length ends at the next label that the code names, so a label of one of its members cuts it short.

`check_data.py` includes each source file in a test file and reads the variables through the game's own declarations. It compares
all numbers with the executable, and all pointers with the symbols that the original addresses name. It links the test with the
whole game.

The generated files are the same for all hosts. New code must keep it so: no bit-fields of mixed types, no `long`.

## Known gaps

- Views of a structure with fixed offsets (`u8 pad[0x1FF8]`, `p + 0x14`, `id * 0xC50`) are wrong if the structure has pointers.
  `gen_data.py` reports a cast of a variable to such a view, but not one of a pointer that was passed around.
- `D_00370918` is declared as bytes. From `0x370958` its range holds a second table of particle operations, which no compiled
  code names. If an overlay uses it, it needs a declaration.
- The hardware pointers of `g_SceDmaChannelTable` need a replacement of the DMA functions.
- Overlays are not compiled yet. Their own data, and their declarations of these variables, have not been checked.
