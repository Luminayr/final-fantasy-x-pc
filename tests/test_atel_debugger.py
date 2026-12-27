#!/usr/bin/env python3
"""Integration test for the embedded ATEL remote debug server and tools/atel_debugger.py.

    python3 tests/test_atel_debugger.py build/ffx [--disc PATH]

Needs a disc image in FFX_DISC (or --disc). Without it, skips with exit code 77.
"""

import argparse
import json
import os
import socket
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DEBUGGER = os.path.join(ROOT, "tools", "atel_debugger.py")
SKIPPED = 77


def find_free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


def run_cli(port: int, cmds: str, raw_json: bool = True, timeout: float = 30.0):
    argv = [sys.executable, DEBUGGER, "--port", str(port), "--wait-connect", "10", "--exec", cmds]
    if raw_json:
        argv.insert(-2, "--json")
    proc = subprocess.run(argv, stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=timeout, text=True)
    if proc.returncode != 0:
        raise AssertionError(f"atel_debugger.py failed (rc={proc.returncode}):\nSTDOUT:\n{proc.stdout}\nSTDERR:\n{proc.stderr}")
    if not raw_json:
        return proc.stdout
    objs = []
    for line in proc.stdout.splitlines():
        line = line.strip()
        if line:
            objs.append(json.loads(line))
    return objs


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("program")
    parser.add_argument("--disc", default=os.environ.get("FFX_DISC"))
    args = parser.parse_args()

    if not args.disc or not os.path.exists(args.disc):
        print("skipped: no disc image (FFX_DISC)")
        return SKIPPED

    port = find_free_port()
    ffx_cmd = [
        args.program,
        "--disc", args.disc,
        "--clock", "20260101120000",
        "--renderer", "null",
        "--sound", "null",
        "--atel-debug-port", str(port),
        "--vsyncs", "15000",
    ]

    proc = subprocess.Popen(ffx_cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    try:
        # 1. Wait until at least one ATEL worker is active (logos/title script loaded).
        deadline = time.monotonic() + 30.0
        active_worker = None
        while time.monotonic() < deadline:
            if proc.poll() is not None:
                out = proc.stdout.read().decode("utf-8", "replace")
                raise AssertionError(f"ffx exited prematurely (rc={proc.returncode}):\n{out[-2000:]}")
            objs = run_cli(port, "status; workers")
            st = next((o for o in objs if "vsync" in o and o.get("ok")), None)
            wk = next((o for o in objs if "workers" in o and o.get("ok")), None)
            assert st is not None and wk is not None, f"unexpected response: {objs}"
            candidates = [w for w in wk["workers"] if w["enabled"] and w["pc"] >= 0]
            if candidates:
                active_worker = candidates[0]
                print(f"connected: vsync={st['vsync']} event={st['event_id']} workers={len(wk['workers'])} active={active_worker['id']}")
                break
            time.sleep(0.15)
        assert active_worker is not None, "timed out waiting for active ATEL worker"

        # 2. Test status, workers, disasm, regs, vars, setvar, pause, bp_add/list/del, step, step_frame, continue!
        wid = active_worker["id"]
        ctrl = active_worker["ctrl"]

        # Test human-readable CLI output as well
        text_out = run_cli(port, f"status; workers; disasm {wid} 8; regs {wid}; vars save 0 16", raw_json=False)
        assert "FFX ATEL Debugger" in text_out, text_out
        assert "Disassembly" in text_out, text_out
        assert "Registers" in text_out, text_out
        assert "Variables [save]" in text_out, text_out

        # Test pause -> disasm -> vars/setvar -> bp_add/bp_list/bp_del -> step -> step_frame -> continue -> stop_game
        script = (
            f"pause; "
            f"status; "
            f"disasm {wid} 6 -1 {ctrl}; "
            f"regs {wid} {ctrl}; "
            f"vars save 0 8; "
            f"setvar save 0 0x5A; "
            f"vars save 0 1; "
            f"setvar save 0 0; "
            f"bp add native 0x0084; "
            f"bp add pc 0x0000 worker={wid}; "
            f"bp list; "
            f"bp del all; "
            f"step 1; "
            f"status; "
            f"step_frame 1; "
            f"status; "
            f"continue; "
            f"stop_game"
        )
        objs = run_cli(port, script, raw_json=True)
        replies = [o for o in objs if "ok" in o]
        events = [o for o in objs if "event" in o]

        assert all(r["ok"] for r in replies), f"some commands failed: {replies}"

        # Verify pause took effect
        paused_events = [e for e in events if e.get("event") == "paused"]
        assert len(paused_events) >= 3, f"expected pause + step + step_frame events, got: {paused_events}"
        reasons = [e.get("reason") for e in paused_events]
        assert "step" in reasons, f"missing step pause event: {reasons}"
        assert "step_frame" in reasons, f"missing step_frame pause event: {reasons}"

        # Verify disasm returned decoded instructions
        disasm_res = next(r for r in replies if "instructions" in r)
        assert len(disasm_res["instructions"]) > 0, "disasm returned no instructions"

        # Verify setvar wrote 0x5A and vars read it back
        setvar_res = [r for r in replies if "old_value" in r]
        assert len(setvar_res) == 2 and setvar_res[0]["value"] == 0x5A, setvar_res
        readback = [r for r in replies if r.get("bank") == "save" and r.get("count") == 1]
        assert readback and readback[0]["values"] == [0x5A], readback

        # Verify breakpoints were added, listed, and cleared
        bp_list_res = next(r for r in replies if "breakpoints" in r)
        assert len(bp_list_res["breakpoints"]) == 2, bp_list_res

        # Wait for ffx to exit cleanly after stop_game
        rc = proc.wait(timeout=10)
        assert rc == 0, f"ffx exited with non-zero code {rc}"
        print("passed")
        return 0
    finally:
        if proc.poll() is None:
            proc.terminate()
            try:
                proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                proc.kill()


if __name__ == "__main__":
    sys.exit(main())
