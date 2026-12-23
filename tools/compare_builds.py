#!/usr/bin/env python3
"""Find the source file that makes two builds of the port behave differently.

usage: python3 tools/compare_builds.py BUILD_A BUILD_B --disc PATH --pad SCRIPT --vsyncs N

Both must be Ninja builds of the same sources with other compiler options, for example -DCMAKE_C_FLAGS=-ftrivial-auto-var-init=zero
and =pattern. The tool runs both, compares the logs, and links mixtures of their object files until one file is left."""
import argparse
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

PARTS = 5


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("a")
    parser.add_argument("b")
    parser.add_argument("--disc", default=os.environ.get("FFX_DISC"), required="FFX_DISC" not in os.environ)
    parser.add_argument("--pad", required=True)
    parser.add_argument("--vsyncs", required=True)
    args = parser.parse_args()
    a, b, pad = map(os.path.abspath, (args.a, args.b, args.pad))
    commands = subprocess.run(["ninja", "-C", a, "-t", "commands", "ffx"], capture_output=True, text=True, check=True).stdout
    link = commands.strip().splitlines()[-1].split("&&")[1].strip()
    game = [o for o in re.findall(r"\S+\.o\b", link) if "/src/game/" in o]
    folder = tempfile.mkdtemp()

    def log(from_b, name):
        """The log of a program that has these files from build B and the others from A."""
        program = os.path.join(folder, name)
        command = re.sub(r"\S+\.o\b", lambda m: os.path.join(b if m[0] in from_b else a, m[0]), link)
        command = re.sub(r"-o \S+", "-o " + program, command)
        subprocess.run(command, shell=True, cwd=a, check=True, capture_output=True)
        run = subprocess.run([program, "--disc", args.disc, "--clock", "20260101120000", "--hang", "0", "--vsyncs", args.vsyncs, "--pad", pad],
                             capture_output=True)
        lines = run.stderr.decode("utf-8", "replace").splitlines()
        return [re.sub(r"0x[0-9a-f]+", "", line) for line in lines if line.startswith("[ffx")] + [str(run.returncode)]

    base, other = log(set(), "a"), log(set(game), "b")
    if base == other:
        print("no difference")
        return 0
    first = next((x, y) for x, y in zip(base + [""], other + [""]) if x != y)
    print(f"first difference:\n  A: {first[0]}\n  B: {first[1]}", flush=True)
    files = game
    with ThreadPoolExecutor(PARTS) as pool:
        while len(files) > 1:
            parts = [files[i::PARTS] for i in range(min(PARTS, len(files)))]
            differs = list(pool.map(lambda p: log(set(p[1]), f"part{p[0]}") != base, enumerate(parts)))
            hits = [p for p, d in zip(parts, differs) if d]
            if not hits:
                print("only several files together make the difference:")
                break
            files = min(hits, key=len)
            print(f"{len(files)} files left", flush=True)
    for f in files[:20]:
        print(re.sub(r".*/(src/game/.*)\.o$", r"\1", f))
    return 1


if __name__ == "__main__":
    sys.exit(main())
