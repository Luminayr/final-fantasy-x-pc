#!/usr/bin/env python3
"""Runs every effect overlay in a battle, outside the story, and reports which of them end, crash or do not end.

    python3 tests/effects.py build/ffx [--effects 0,5-9] [--jobs 6] [--log FOLDER] [--expect FILE]

An effect runs as that of a command of Tidus on an enemy first. If it does not end, it runs in other ways, because many are made
for certain fighters: on the party, of a monster on the party, on six targets, on itself, and as the effect of an event. The
program plays the beginning of the game up to the second battle (tests/new_game.pad), runs effects one after the other, and
starts again behind one that crashes or does not end. An effect that fails after others is tried again alone.

--expect FILE lists the effects that are known to fail; the test fails if another one does. Needs the user's own disc image in
FFX_DISC (or --disc), otherwise it is skipped with exit code 77."""
import argparse, collections, os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
START = 60000       # vertical blank: the battle waits for a command
EFFECTS = 714       # numbers that the game's table of effects has
PARTY, ENEMY = 1 << 0 | 1 << 2, 1 << 20
VARIANTS = {"enemy": ["--effect-targets", str(ENEMY)],
            "party": ["--effect-targets", str(PARTY)],
            "monster": ["--effect-actor", "20", "--effect-targets", str(PARTY)],
            "all": ["--effect-actor", "20", "--effect-targets", "0x3f"],
            "itself": ["--effect-actor", "20", "--effect-targets", str(ENEMY)],
            "event": ["--event-effects"]}


def pad(folder):
    """tests/new_game.pad without the presses after START"""
    lines = []
    for line in open(os.path.join(HERE, "new_game.pad")):
        if re.match(r"\d", line):
            if int(line.split()[0]) >= START:
                continue
            line = re.sub(r"UNTIL=(\d+)", lambda m: f"UNTIL={min(int(m[1]), START)}", line)
        lines.append(line)
    path = os.path.join(folder, "effects.pad")
    with open(path, "w") as f:
        f.writelines(lines)
    return path


def numbers(text):
    out = []
    for part in text.split(","):
        first, _, last = part.partition("-")
        out += range(int(first), int(last or first) + 1)
    return out


class Runner:
    def __init__(self, args, folder):
        self.args, self.folder, self.pad = args, folder, pad(folder)
        self.alone = []      # what failed behind other effects and ran to its end alone

    def run(self, effects, variant):
        """{effect: (result, detail)} of one run; the effects behind the first failure are missing"""
        command = [self.args.program, "--disc", self.args.disc, "--clock", "20260101120000", "--pad", self.pad, "--check-heap",
                   "--effect-start", str(START + 200), "--effects", ",".join(map(str, effects)), "--effect-time", str(self.args.time)] + VARIANTS[variant]
        name = os.path.join(self.args.log or self.folder, f"{variant}-{effects[0]}.log")
        with open(name, "wb") as log:
            try:
                code = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, timeout=self.args.timeout).returncode
            except subprocess.TimeoutExpired:
                code = "timeout"
        text = open(name, "rb").read().decode("utf-8", "replace")
        results, current = {}, None
        for m in re.finditer(r"\] effect (\d+): (.*)", text):
            current = int(m[1])
            if m[2].startswith("ended"):
                results[current] = ("ok", re.search(r"\d+", m[2])[0])
            elif m[2] == "no file":
                results[current] = ("none", "")
            elif m[2].startswith("does not"):
                results[current] = ("hang", m[2])
        if current is None:
            sys.exit(f"the program did not reach the battle, see {name}\n{text[-2000:]}")
        if len(results) < len(effects) and current not in results:
            stack = re.findall(r"^\d+ +\S+ +0x\S+ (\S+) \+", text, re.M)
            fatal = re.findall(r"^(?:\[ffx \d+\] )?(.*(?:fatal|broken|ERROR: Addr|ffx: ).*)$", text, re.M)
            found = [f for f in stack if f not in ("crash", "_sigtramp")][:3]
            results[current] = ("crash", " < ".join(found) + (" | " + fatal[-1][:150] if fatal else "") or f"exit code {code}")
        return results

    def group(self, effects, variant):
        out, left = {}, list(effects)
        while left:
            results = self.run(left, variant)
            bad = [e for e in results if results[e][0] in ("crash", "hang")]
            if bad and bad[0] != left[0]:      # not the first of this run: is it to blame itself?
                before = results[bad[0]]
                results[bad[0]] = self.run(bad, variant)[bad[0]]
                if results[bad[0]][0] == "ok":
                    self.alone.append((bad[0], variant, before))
            out.update(results)
            left = [e for e in left if e not in results]
        return out


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("program")
    parser.add_argument("--disc", default=os.environ.get("FFX_DISC"))
    parser.add_argument("--effects", default=f"0-{EFFECTS - 1}")
    parser.add_argument("--jobs", type=int, default=6)
    parser.add_argument("--time", type=int, default=7200, help="vertical blanks for one effect")
    parser.add_argument("--timeout", type=int, default=3600, help="seconds for one run of the program")
    parser.add_argument("--log", help="keep the logs in this folder")
    parser.add_argument("--expect", help="file with the effects that are known to fail")
    args = parser.parse_args()
    if not args.disc or not os.path.exists(args.disc):
        print("skipped: no disc image (FFX_DISC)")
        return 77
    if args.log:
        os.makedirs(args.log, exist_ok=True)
    effects = numbers(args.effects)
    with tempfile.TemporaryDirectory() as folder, ThreadPoolExecutor(args.jobs) as pool:
        runner, results = Runner(args, folder), {}
        for variant in VARIANTS:
            todo = [e for e in effects if results.get(e, ("",))[0] not in ("ok", "none")]
            size = max(1, min(32, -(-len(todo) // args.jobs)))
            for part in pool.map(lambda g: runner.group(g, variant), [todo[i:i + size] for i in range(0, len(todo), size)]):
                for e, (result, detail) in part.items():
                    if e in results and result != "ok":
                        detail = f"{results[e][1]}; {variant}: {result} {detail}"
                        result = results[e][0]
                    results[e] = (result, detail, variant)
    known = set()
    if args.expect:
        known = {int(line.split()[0]) for line in open(args.expect) if re.match(r"\d", line)}
    for e in effects:
        if results[e][0] in ("crash", "hang"):
            print(f"effect {e}: {results[e][0]} {results[e][1]}{' (known)' if e in known else ''}")
    for e, variant, (result, detail) in sorted(runner.alone):
        print(f"effect {e}: ran to its end only alone ({variant}); behind other effects: {result} {detail}")
    count = collections.Counter(results[e][0] for e in effects)
    kinds = collections.Counter(results[e][2] for e in effects if results[e][0] == "ok")
    print(f"{count['ok']} effects ran to their end ({', '.join(f'{v}: {kinds[v]}' for v in VARIANTS if kinds[v])}), "
          f"{count['crash']} crashed, {count['hang']} did not end, {count['none']} numbers have no file")
    new = [e for e in effects if results[e][0] in ("crash", "hang") and e not in known]
    return 1 if new else 0


if __name__ == "__main__":
    sys.exit(main())
