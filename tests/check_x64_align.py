#!/usr/bin/env python3
"""Static x86-64 SSE alignment verifier for ffx / ffx.exe.

Parses port/data/ee_symbols.S and disassembles an x86-64 binary with objdump/llvm-objdump,
failing if any global symbol whose ee_symbols.S offset is not 16-byte aligned is directly
loaded/stored via an aligned SSE instruction (movaps / movdqa).
"""
import argparse
import re
import shutil
import subprocess
import sys


def load_symbols(path):
    syms = {}
    with open(path) as f:
        for ln in f:
            m = re.match(r'at\s+(\w+),\s+"([^"]+)",\s+(0x[0-9a-fA-F]+)', ln)
            if m:
                syms[m.group(2)] = (m.group(1), int(m.group(3), 16))
    return syms


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("binary", help="Path to x86-64 ffx or ffx.exe")
    ap.add_argument("--symbols", default="port/data/ee_symbols.S", help="Path to ee_symbols.S")
    args = ap.parse_args()

    objdump = shutil.which("llvm-objdump") or shutil.which("objdump")
    if not objdump:
        print("check_x64_align: objdump/llvm-objdump not found", file=sys.stderr)
        return 1

    sym_off = load_symbols(args.symbols)
    p = subprocess.Popen([objdump, "-d", args.binary], stdout=subprocess.PIPE, text=True)

    # Track register -> symbol ONLY for direct base-address loads, clearing the register
    # whenever it is overwritten by another instruction.
    bad = {}
    cur_fn = ""
    reg_sym = {}

    load_ref_re = re.compile(r"(?:movq|leaq)\s+[^,]+,\s*(%r\w+)\s+#\s+0x[0-9a-fA-F]+\s+<(?:__imp_|\.refptr\.)?([^>+]+)>")
    dst_reg_re = re.compile(r",\s*(%r\w+)\s*(?:#.*)?$")
    mem_op_re = re.compile(r"\((%r\w+)(?:,(%r\w+))?")
    rip_sym_re = re.compile(r"#\s+0x[0-9a-fA-F]+\s+<(?:__imp_|\.refptr\.)?([^>+]+)>")

    for ln in p.stdout:
        if ln.endswith(":\n") and "<" in ln:
            cur_fn = ln.strip()
            reg_sym = {}
            continue
        m = load_ref_re.search(ln)
        if m:
            reg_sym[m.group(1)] = m.group(2)
            continue
        if ("movaps" in ln or "movdqa" in ln) and "(" in ln:
            if "%rip" in ln:
                mr = rip_sym_re.search(ln)
                if mr:
                    sym = mr.group(1)
                    if sym in sym_off and (sym_off[sym][1] & 15) != 0:
                        base, off = sym_off[sym]
                        bad.setdefault(sym, (base, hex(off), off & -off, cur_fn, ln.strip()))
            else:
                mm = mem_op_re.search(ln)
                if mm:
                    for r in (mm.group(1), mm.group(2)):
                        if r and r in reg_sym:
                            sym = reg_sym[r]
                            if sym in sym_off and (sym_off[sym][1] & 15) != 0:
                                base, off = sym_off[sym]
                                bad.setdefault(sym, (base, hex(off), off & -off, cur_fn, ln.strip()))
            continue
        # Invalidate register tracking if another instruction writes to a tracked register
        md = dst_reg_re.search(ln)
        if md and md.group(1) in reg_sym:
            del reg_sym[md.group(1)]

    rc = p.wait()
    if rc != 0:
        print(f"check_x64_align: objdump exited with {rc}", file=sys.stderr)
        return rc

    if bad:
        print(f"check_x64_align: FAIL — {len(bad)} unaligned ee_symbols.S globals used with movaps/movdqa:", file=sys.stderr)
        for sym, info in sorted(bad.items()):
            print(f"  {sym:36s} {info[0]:10s} {info[1]:10s} align={info[2]:2d}  {info[3]}\n    {info[4]}", file=sys.stderr)
        return 1

    print(f"check_x64_align: PASS (0 unaligned movaps/movdqa global accesses in {args.binary})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
