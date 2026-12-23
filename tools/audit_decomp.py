#!/usr/bin/env python3
"""List places in the decomp where the import would change the meaning: python3 tools/audit_decomp.py PATH_TO_DECOMP
An empty asm statement can copy one variable to another (an output tied to an input, or "=r" alone)."""
import os, re, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from import_decomp import EMPTY, closing

root = sys.argv[1]
for f in subprocess.run(["git", "-C", root, "ls-files", "src/game", "include", "overlays"], capture_output=True, text=True).stdout.split():
    if not f.endswith((".c", ".h", ".inc")):
        continue
    text = open(os.path.join(root, f), encoding="utf-8", errors="replace").read()
    for m in EMPTY.finditer(text):
        body = " ".join(text[m.start():closing(text, text.index("(", m.start())) + 1].split())
        if re.search(r'"=|"\d"|"\+\w*"[^:]*:\s*"\d', body):
            print(f"{f}:{text.count(chr(10), 0, m.start()) + 1}: {body[:150]}")
