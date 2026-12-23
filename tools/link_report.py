#!/usr/bin/env python3
"""Count the symbols that the compiled game still needs: python3 tools/link_report.py BUILD_DIR PATH_TO_DECOMP [--list KIND]

Kinds: game (functions of the game), sdk (functions of the PS2 libraries), data (variables and tables), devkit (functions
at 0x02000000 and above, in memory that only the developers' console had), other (not in the symbol table of the decomp)."""
import collections, glob, os, re, subprocess, sys

build, decomp = sys.argv[1:3]
want = sys.argv[4] if "--list" in sys.argv else None
objects = glob.glob(os.path.join(build, "**", "*.o"), recursive=True) + glob.glob(os.path.join(build, "**", "*.obj"), recursive=True)
if not objects:
    sys.exit("no object files in " + build)
prefix = "_" if sys.platform == "darwin" else ""
names = lambda flag: {l.split()[-1].removeprefix(prefix) for l in subprocess.run(["nm", flag, *objects], capture_output=True, text=True).stdout.splitlines()
                      if l.strip() and not l.endswith(":")}
table = {m[1]: (int(m[2], 16), "type:func" in m[3]) for m in
         re.finditer(r"^(\S+) = 0x([0-9a-fA-F]+);(.*)$", open(os.path.join(decomp, "config/symbol_addrs.txt")).read(), re.M)}
defined = names("-gU" if prefix else "--defined-only")
missing = collections.defaultdict(list)
for n in sorted(names("-gu" if prefix else "-u") - defined):
    address, func = table.get(n, (0, False))
    missing["devkit" if re.match(r"func_20[0-9A-F]{5}$", n) else "other" if not address else "data" if not func else "game" if address < 0x2DDA00 else "sdk"].append(n)
print(f"{len(objects)} objects, {len(defined)} symbols defined")
for kind in ("game", "sdk", "data", "devkit", "other"):
    print(f"  {kind:6} {len(missing[kind]):5} missing")
if want:
    print("\n".join(missing[want]))
