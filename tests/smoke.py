#!/usr/bin/env python3
"""Runs the port with scripted input and checks how far the game comes.

    python3 tests/smoke.py build/ffx [--short]

Needs the user's own disc image in FFX_DISC (or --disc). Without it the test is skipped with exit code 77."""
import argparse
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SKIPPED = 77

# (what the log must say, what it means), in this order
SHORT = [
    ("event: 348", "logos"),
    ("event: 349", "title"),
    ("event: 23", "New Game: choice of the sphere grid"),
    ("event: 132", "'Listen to my story'"),
    ("event: 368", "Dream Zanarkand"),
]
LONG = SHORT + [
    ("event: 376", "walk to the stadium"),
    ("event: 371", "stadium"),
    ("movie mode: 1", "movie"),
    ("movie mode: 0", "end of the movie"),
    ("event: 370", "highway, Auron"),
    ("event: 366", "'It begins'"),
    ("event: 389", "Sinscales"),
    ("battle status: 1", "first battle"),
    ("fighter 27: 0 of 100 HP", "first Sinscale defeated"),
    ("battle status: 0", "first battle won"),
    ("battle status: 1", "second battle"),
    ("fighter 20: 0 of 2400 HP", "Sinspawn Ammes defeated"),
    ("battle status: 0", "second battle won"),
    ("event: 367", "scene after the battles"),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("program")
    parser.add_argument("--disc", default=os.environ.get("FFX_DISC"))
    parser.add_argument("--short", action="store_true")
    parser.add_argument("--timeout", type=int, default=1800)
    args = parser.parse_args()
    if not args.disc or not os.path.exists(args.disc):
        print("skipped: no disc image (FFX_DISC)")
        return SKIPPED
    steps, vsyncs = (SHORT, 11000) if args.short else (LONG, 69500)
    if os.environ.get("FFX_SOUND") in ("iop", "native"):
        steps = [("sound: the driver runs", f"{os.environ.get('FFX_SOUND')} sound driver")] + steps
    command = [args.program, "--disc", args.disc, "--clock", "20260101120000", "--check-heap", "--vsyncs", str(vsyncs),
               "--pad", os.path.join(HERE, "new_game.pad")]
    try:
        run = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=args.timeout)
    except subprocess.TimeoutExpired:
        print(f"FAILED: no end after {args.timeout} seconds")
        return 1
    lines = run.stdout.decode("utf-8", "replace").splitlines()
    at = 0
    missing = None
    for text, meaning in steps:
        found = next((i for i in range(at, len(lines)) if re.sub(r"^\[ffx \d+\] ", "", lines[i]) == text), None)
        if found is None:
            missing = f"{text} ({meaning})"
            break
        print(f"{lines[found]}   {meaning}")
        at = found + 1
    errors = [line for line in lines if "heap reports an error" in line]
    if run.returncode or missing or errors:
        print("FAILED:", f"exit code {run.returncode}" if run.returncode else missing or errors[0])
        print("\n".join(lines[-40:]))
        return 1
    print("passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
