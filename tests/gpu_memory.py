#!/usr/bin/env python3
"""Check the peak footprint of continuous Metal rendering, including GPU allocations."""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile

PAD = Path(__file__).with_name("new_game.pad")
BLANKS = 24000
LIMIT = 1024 * 1024 * 1024


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program")
    parser.add_argument("--disc", default=os.environ.get("FFX_DISC"))
    args = parser.parse_args()
    if sys.platform != "darwin" or not args.disc or not Path(args.disc).exists():
        print("skipped: needs macOS and a disc image (FFX_DISC)")
        return 77

    with tempfile.TemporaryDirectory() as folder:
        command = ["/usr/bin/time", "-l", args.program, "--disc", args.disc, "--card", folder,
                   "--clock", "20260101120000", "--pad", str(PAD), "--sound", "null",
                   "--renderer", "gs", "--scale", "1", "--aspect", "4:3", "--vsyncs", str(BLANKS)]
        run = subprocess.run(command, env=dict(os.environ, LC_ALL="C", FFX_CONFIG=str(Path(folder) / "settings.ini")),
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    log = run.stdout.decode("utf-8", "replace")
    peak = re.search(r"^\s*(\d+)\s+peak memory footprint\s*$", log, re.M)
    if (run.returncode or not peak or "GPU: metal" not in log or "renderer: gs" not in log
            or "event: 368" not in log or f"[ffx {BLANKS}] stop: the requested number of vertical blanks" not in log):
        print(log)
        print("FAILED: incomplete Metal run or missing macOS footprint")
        return 1
    size = int(peak.group(1))
    print(f"{BLANKS} blanks, peak memory footprint {size} bytes, limit {LIMIT}")
    return int(size > LIMIT)


if __name__ == "__main__":
    sys.exit(main())
