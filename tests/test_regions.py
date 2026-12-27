#!/usr/bin/env python3
"""Verify multi-region SHA-256 detection, 50/60 Hz timing, and executable loading against real ELFs."""
import os, subprocess, sys

TARGETS = [
    ("pal",     "baserom/SCES_504.90",         "SCES_504.90", 50, 960, 20000000),
    ("intl",    "baserom/intl/SLPM_675.13",    "SLPM_675.13", 60, 800, 16666667),
    ("jp-intl", "baserom/jp-intl/SLPS_250.88", "SLPS_250.88", 60, 800, 16666667),
    ("usa",     "baserom/usa/SLUS_203.12",     "SLUS_203.12", 60, 800, 16666667),
    ("jp",      "baserom/jp/SLPS_250.50",      "SLPS_250.50", 60, 800, 16666667),
]


def main():
    if len(sys.argv) < 2:
        sys.exit("usage: test_regions.py PATH_TO_FFX [PATH_TO_DECOMP]")
    ffx = sys.argv[1]
    decomp = sys.argv[2] if len(sys.argv) > 2 else os.environ.get("FFX_DECOMP", "/Users/hasik/Projects/final-fantasy-x-decomp")
    if not os.path.isdir(os.path.join(decomp, "baserom")):
        print(f"skip: no baserom in {decomp}")
        sys.exit(77)

    tested = 0
    for key, rel, elf_name, hz, audio_frames, field_ns in TARGETS:
        path = os.path.join(decomp, rel)
        if not os.path.isfile(path):
            print(f"skip missing {path}")
            continue
        res = subprocess.run([ffx, "--check-exe", path], capture_output=True, text=True)
        if res.returncode != 0:
            sys.exit(f"FAIL {key} ({path}): rc={res.returncode} stderr={res.stderr.strip()}")
        out = res.stdout.strip()
        expected = [
            f"region={key}",
            f"elf={elf_name}",
            f"hz={hz}",
            f"audio_frames={audio_frames}",
            f"field_ns={field_ns}",
        ]
        for token in expected:
            if token not in out:
                sys.exit(f"FAIL {key}: expected '{token}' in '{out}'")
        print(f"PASS {key:8s}: {out}")
        tested += 1

    if tested == 0:
        sys.exit(77)
    print(f"Verified {tested}/{len(TARGETS)} real region executables.")


if __name__ == "__main__":
    main()
