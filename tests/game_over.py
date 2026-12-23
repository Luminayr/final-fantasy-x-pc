#!/usr/bin/env python3
"""Loses the second battle: Game Over has to run its overlay until a button is pressed and lead back to the title.

    python3 tests/game_over.py build/ffx

--lose-battle lets the party die at --effect-start; everything behind that is the game's own. Needs the user's own disc image in
FFX_DISC (or --disc), otherwise it is skipped with exit code 77."""
import argparse, os, re, subprocess, sys, tempfile
import effects

LOST = 60200
BUTTON = 61500
STEPS = [
    ("fighter 0: 0 of", "Tidus dies"),
    ("effect overlay 670", "Game Over"),
    ("battle status: 30", "waits for a button"),
    ("battle status: 32", "ends the overlay"),
    ("battle status: 0", "end of the battle"),
    ("event: 349", "title"),
]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("program")
    parser.add_argument("--disc", default=os.environ.get("FFX_DISC"))
    parser.add_argument("--timeout", type=int, default=1800)
    args = parser.parse_args()
    if not args.disc or not os.path.exists(args.disc):
        print("skipped: no disc image (FFX_DISC)")
        return 77
    with tempfile.TemporaryDirectory() as folder:
        pad = effects.pad(folder)
        with open(pad, "a") as f:
            f.write(f"{BUTTON} 4 CROSS\n")
        run = subprocess.run([args.program, "--disc", args.disc, "--clock", "20260101120000", "--check-heap", "--pad", pad, "--lose-battle",
                              "--effect-start", str(LOST), "--vsyncs", "63000"], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=args.timeout)
    text = run.stdout.decode("utf-8", "replace")
    lines = [(int(m[1]), m[2]) for m in re.finditer(r"^\[ffx (\d+)\] (.*)$", text, re.M)]
    lines, at = [(t, line) for t, line in lines if t >= LOST], 0
    for expected, meaning in STEPS:
        found = next((i for i in range(at, len(lines)) if lines[i][1].startswith(expected)), None)
        if found is None:
            print("\n".join(text.splitlines()[-40:]))
            print(f"FAILED: '{expected}' ({meaning}) is missing")
            return 1
        if expected == "battle status: 32" and lines[found][0] < BUTTON:
            print("FAILED: Game Over ended without a button")
            return 1
        print(f"ok  {lines[found][0]:6}  {meaning}")
        at = found + 1
    if run.returncode != 0 or "is not part of this program" in text[text.find("effect overlay 670"):]:
        print(f"FAILED: exit code {run.returncode}, or Game Over was the stand-in")
        return 1
    print("passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
