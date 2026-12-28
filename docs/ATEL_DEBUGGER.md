# ATEL Remote Debugger

Final Fantasy X's event, field, and battle scripts run on the **ATEL** bytecode virtual machine. On the PlayStation 2, ATEL scripts were debugged over Sony's DECI2 / devkit tooling. This PC port includes an embedded **ATEL Remote Debug Server** inside `ffx` and a standalone debugger client in [tools/atel_debugger.py](../tools/atel_debugger.py).

## Quick Start

1. Launch `ffx` with the ATEL debug server enabled (off by default for zero overhead):

```sh
./build/ffx --disc /path/to/ffx.iso --window --atel-debug
```

Or specify a custom TCP port / environment variable:

```sh
./build/ffx --disc /path/to/ffx.iso --atel-debug-port 20000
# or:
FFX_ATEL_DEBUG=1 ./build/ffx --disc /path/to/ffx.iso
```

The server binds exclusively to `127.0.0.1` (default port `19999`).

2. Connect the standalone debugger from another terminal:

```sh
python3 tools/atel_debugger.py
# or with custom port:
python3 tools/atel_debugger.py --port 20000
```

## Non-Interactive / Scripting Mode

Run commands and exit cleanly (useful for automation, inspection scripts, and CI):

```sh
python3 tools/atel_debugger.py --port 19999 --exec "status; workers; disasm 0 12; vars save 0xA00 4 2"
python3 tools/atel_debugger.py --port 19999 --json --exec "status"
```

## Interactive Commands

| Command | Aliases | Description |
|---|---|---|
| `status` | `st` | Current vsync, frame, event ID, map ID, story progress, battle/movie/menu state, paused state, controller & worker counts |
| `workers [ctrl]` | `w` | List active ATEL workers (controller, ID, type, entry, slot, PC, enabled/init/exec state, stack depth, character ID, wait function) |
| `disasm [worker] [count] [pc] [ctrl]` | `d` | Disassemble ATEL bytecode around worker's `pc` with opcode mnemonics, native function names, constants, and jump targets |
| `regs [worker] [ctrl]` | `r` | Dump worker operand stack, actor `intRegs[0..3]` & `floatRegs[0..9]`, binding `R0`/`R1`/`F`, call stack, and wait state |
| `vars <bank> [start] [count] [width] [worker]` | `v` | Inspect ATEL variable banks (`save`, `common`, `share`, `private`, `flags`) with width 1, 2, or 4 bytes |
| `setvar <bank> <index> <value> [width] [worker]` | `sv` | Live-edit an ATEL variable at byte offset `index` |
| `pause` | `p` | Pause ATEL execution (debug server remains responsive; watchdog will not fire) |
| `continue` | `c`, `cont` | Resume ATEL execution |
| `step [count]` | `s` | Single-step `count` ATEL bytecode instructions and pause |
| `step_frame [count]` | `sf` | Advance `count` vertical blanks and pause |
| `bp add <pc\|native> <val\|name> [worker=N] [ctrl=N] [event=N]` | `b`, `bp_add` | Set a breakpoint on bytecode PC offset or native call ID / name (e.g. `bp add native MsgWaitEx` or `bp add native 0x0084`) |
| `bp del <id\|all>` | `bp_del` | Delete one or all breakpoints |
| `bp list` | `bl`, `bp_list` | List all breakpoints and hit counts |
| `trace <on\|off>` | `t` | Stream live ATEL native calls and event/map transitions |
| `jump <event_id> [entry]` | `j` | Trigger a live event jump (`AtelSetEventJumpNoFade`) |
| `watch [interval_sec]` | | Live auto-refreshing terminal dashboard (Ctrl-C returns to REPL) |
| `lookup <name_or_hex>` | | Search the built-in table of 1,489 ATEL native functions |
| `stop_game` | | Cleanly stop the remote `ffx` process |
| `quit` | `q`, `detach` | Disconnect cleanly (automatically resumes the game if paused) |

## Wire Protocol (Line-Delimited JSON)

The embedded server (`port/platform/atel_dbg.c`) listens on `127.0.0.1:<port>` and speaks UTF-8 newline-delimited JSON (it also accepts plain-text commands for quick `nc`/`telnet` inspection).

### Request

```json
{"id": 1, "cmd": "disasm", "ctrl": 0, "worker": 0, "count": 12}
```

### Response

```json
{"id": 1, "ok": true, "ctrl": 0, "worker": 0, "pc": 42, "code_bytes": 1024, "instructions": [...]}
```

Errors return `{"id": 1, "ok": false, "error": "..."}`.

### Async Events (Server -> Client)

Notifications have an `"event"` field and no `"id"`:

- Pause / breakpoint / step completion:
  ```json
  {"event":"paused","reason":"breakpoint","vsync":1234,"ctrl":0,"worker":3,"pc":256,"op":53,"arg":132,"bp_id":1}
  ```
- Live trace (when `trace on`):
  ```json
  {"event":"trace","kind":"native","vsync":1234,"ctrl":0,"worker":3,"pc":256,"op":53,"func":132}
  {"event":"trace","kind":"event","vsync":1240,"event_id":349,"map_id":23}
  ```

### Supported Server Commands

- `status`
- `workers` (`ctrl`)
- `disasm` (`ctrl`, `worker`, `count`, `pc`)
- `regs` (`ctrl`, `worker`)
- `vars` (`bank`, `start`, `count`, `width`, `ctrl`, `worker`)
- `setvar` (`bank`, `index`, `value`, `width`, `ctrl`, `worker`)
- `pause`
- `continue`
- `step` (`count`)
- `step_frame` (`count`)
- `bp_add` (`kind`: `"pc"|"native"`, `value`, `worker`, `ctrl`, `event`)
- `bp_del` (`bp_id` or `"all"`)
- `bp_list`
- `trace` (`enabled`: `true|false`)
- `jump` (`event_id`, `entry`)
- `stop_game`
- `quit`


## Advanced Features (PS2 TOOL / ATEL Studio Parity)

### Variable & Memory Watchpoints (`wp`)
Monitor any variable bank (`save`, `common`, `share`, `private`, `flags`) or raw EE RAM (`mem`) address for live changes. Whenever any ATEL opcode or C native function modifies the watched value, the VM pauses immediately and reports `old -> new` along with the active worker and PC:
```text
wp add save 0x0000 2       # watch story_progress (u16)
wp add mem 0x0031CE70 4    # watch raw EE RAM address (i32)
wp list
wp del 1                   # or: wp del all
```

### Live Bytecode Patching & Hot-Reload (`patch`, `reload`)
Edit loaded ATEL bytecode in RAM without restarting the game, or hot-reload an entire script binary from host disk (like Sony's `host0:` devkit workflow):
```text
patch 0x0120 0000          # replace 2 bytes at PC +0x0120 with NOPs
reload /path/to/code.bin   # hot-reload bytecode into controller 0
reload                     # reload current event cleanly from disc / mods/
```

### Live ATEL-to-C Decompiler & Symbolic Names (`decompile`, `sym`)
Decompile any worker's bytecode into readable C-like pseudocode with jump labels, native function names, and symbolic variable names:
```text
decompile 0 64             # decompile 64 instructions from worker 0
sym var_12 tidus_talked    # define a custom symbol name
```

### ATEL Studio Web GUI (`tools/atel_studio.py`)
Launch the zero-dependency browser IDE connected to `ffx --atel-debug`:
```sh
python3 tools/atel_studio.py --open
```
Opens `http://127.0.0.1:19998/` with live worker list, click-to-breakpoint Disassembly & Decompiled C tabs, live variable editor + one-click watchpoints, RAM bytecode patcher, hot-reload, and real-time event/trace console.
