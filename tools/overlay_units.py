"""What the decomp knows about the effect overlays: the units (C files), where each lies in which overlay, and the offsets of its
functions. Used by tools/gen_overlays.py.

Everything comes from the commit that UPSTREAM names. The offsets need the original compiler, which runs in the Docker image
`ffx-decomp` (see the decomp's README) with the compilers of DECOMP/tools/cc. Results are kept in build/overlay_units."""
import collections, hashlib, json, os, re, subprocess, tarfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BASE = 0x01B00000
WORK = os.path.join(ROOT, "build/overlay_units")

IN_DOCKER = r"""
import json, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, "/work/overlays")
os.chdir("/work")
import verify_overlays as v
def one(item):
    i, u = item
    o = f"/tmp/{i}.o"
    subprocess.run([u.get("cc", "tools/cc/ee-gcc2.9-991111-01/bin/ee-gcc"), "-c", *u.get("cflags", ["-O2"]), "-G0", "-g0",
                    "-Iinclude", "-Ioverlays", u["src"], "-o", o], check=True, capture_output=True)
    subprocess.run(["mipsel-linux-gnu-objcopy", o, o], check=True)
    out = subprocess.run(["mipsel-linux-gnu-nm", o], check=True, capture_output=True, text=True).stdout
    os.remove(o)
    return u["src"], out
with ThreadPoolExecutor(6) as pool:
    json.dump(list(pool.map(one, enumerate(v.OVERLAY_UNITS))), open("/out/nm.json", "w"))
"""


def prepare(decomp):
    commit = open(os.path.join(ROOT, "UPSTREAM")).read().split()[1]
    tree = os.path.join(WORK, commit[:12])
    if not os.path.exists(os.path.join(tree, "nm.json")):
        src = os.path.join(tree, "src")
        os.makedirs(src, exist_ok=True)
        tar = os.path.join(tree, "x.tar")
        subprocess.run(["git", "-C", decomp, "archive", "-o", tar, commit, "include", "overlays", "config", "src/game", "tools"], check=True)
        with tarfile.open(tar) as t:
            t.extractall(src, filter="data")
        os.remove(tar)
        subprocess.run(["docker", "run", "--rm", "-v", f"{src}:/work:ro", "-v", f"{os.path.join(decomp, 'tools/cc')}:/work/tools/cc:ro",
                        "-v", f"{tree}:/out", "-w", "/work", "ffx-decomp", "python3", "-B", "-c", IN_DOCKER], check=True)
    return tree


# a function that got its name in the C files, but not in two of the manifests
RENAMED = {"doze_ball_impact_cb": "func_01B00F60"}


# functions that the decomp has no C for, written from the instructions: file, overlay, start, end, [(offset, function)], symbols used
WRITTEN = [
    ("overlays/group11/09357/ovl_09357_port_0558.c", 9357, 0x01B00558, 0x01B00764, [(0, "flamethrower_init_aim_seq")],
     ["D_01B01108", "D_01B01118", "D_01B01124", "D_01B01128", "D_01B0112C"], {"flamethrower_wait_ready_seq": 0x01B00768}),
]


class Unit:
    """One compiled copy of a C file. `spots`: overlay -> [(start, end, {symbol: address})]."""
    def __init__(self, src, functions, undefined):
        self.src, self.functions, self.undefined = src, functions, undefined
        rel = src[:-2].removeprefix("overlays/").removeprefix("group11/")
        stem = "".join(c if c.isalnum() or c == "_" else "_" for c in rel)
        self.stem = ("ovl_" + stem) if stem[:1].isdigit() else stem
        self.spots = collections.defaultdict(list)


def load(decomp):
    """(units, {resident name: address})"""
    tree = prepare(decomp)
    src = os.path.join(tree, "src")
    decode = lambda x: {k: decode(v) for k, v in x.items()} if isinstance(x, dict) else [decode(v) for v in x] if isinstance(x, list) else \
        int(x, 16) if isinstance(x, str) and re.fullmatch(r"0x[0-9a-fA-F]+", x) else x
    names = {n: a for n, a in decode(json.load(open(os.path.join(src, "overlays/resident_symbols.json")))).items()}
    for line in open(os.path.join(src, "config/names_applied.tsv")):
        p = line.rstrip("\n").split("\t")
        if len(p) >= 4 and p[3] == "data" and not line.startswith("#"):
            names.setdefault(p[2], int(p[0], 16))
    for line in open(os.path.join(src, "config/funcs.txt")):
        p = line.split()
        if len(p) >= 2:
            names.setdefault(p[0], int(p[1], 16))
    listing = json.load(open(os.path.join(tree, "nm.json")))
    units, at = {}, 0
    for path in sorted(p for p in (os.path.join(src, "overlays/group11", d, "units.json") for d in os.listdir(os.path.join(src, "overlays/group11")))
                       if os.path.exists(p)):
        for u in decode(json.load(open(path))):
            name = os.path.relpath(os.path.join(os.path.dirname(path), u["src"]), src)
            assert listing[at][0] == name
            functions, undefined = [], []
            for line in listing[at][1].splitlines():
                p = line.split()
                if p[-2] in "Tt" and p[-1][0] != "$" and p[-1] not in ("gcc2_compiled.", "__gnu_compiled_c", "__gnu_compiled_cplusplus"):
                    functions.append((int(p[0], 16), p[-1]))
                elif p[-2] == "U":
                    undefined.append(p[-1])
            at += 1
            for l in u.get("container_layouts") or [u]:
                for new, old in RENAMED.items():
                    if old in l["syms"]:
                        l["syms"].setdefault(new, l["syms"][old])
            unit = units.setdefault(name, Unit(name, sorted(functions), undefined))
            assert unit.functions == sorted(functions)
            for l in u.get("container_layouts") or [dict(u, cid=c) for c in u["containers"]]:
                unit.spots[l["cid"]].append((l["text_start"], l["text_end"], l["syms"]))
    for name, overlay, start, end, functions, data, called in WRITTEN:
        unit = units[name] = Unit(name, functions, [*data, *called])
        unit.spots[overlay].append((start, end, {**{n: int(n[2:], 16) for n in data}, **called}))
    return list(units.values()), names


def load_image(decomp, overlay):
    return open(os.path.join(decomp, "build/overlay-audit", f"overlay-group11-file{overlay:05d}.bin"), "rb").read()
