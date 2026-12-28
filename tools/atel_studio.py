#!/usr/bin/env python3
"""FFX ATEL Studio — Live Browser GUI for the Final Fantasy X ATEL Remote Debugger.

Connects to a running `ffx --atel-debug` instance (TCP 127.0.0.1:19999) and
serves a zero-dependency IDE-style Web UI on http://127.0.0.1:19998 with:
  - Live worker inspector & execution controls (Pause/Continue/Step/Step Frame/Jump)
  - Disassembly with click-to-toggle breakpoints
  - Live ATEL-to-C pseudocode decompiler with symbolic variable/event names
  - Variable/memory watchpoints & live variable editor
  - Live bytecode patching & script hot-reload
  - Real-time trace & watchpoint/breakpoint event console
"""

import argparse
import json
import os
import sys
import threading
import time
import urllib.parse
import webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from atel_debugger import ATEL_NATIVES, ATEL_OPCODES, AtelClient, format_native
from atel_decompiler import KNOWN_EVENTS, KNOWN_SYMBOLS, decompile_instructions

HTML_PAGE = r"""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>FFX ATEL Studio</title>
<style>
  :root {
    --bg: #0f1218; --panel: #161b24; --panel2: #1d2430; --border: #2a3446;
    --text: #dce4f2; --muted: #8492a6; --accent: #56b6c2; --blue: #61afef;
    --green: #98c379; --yellow: #e5c07b; --red: #e06c75; --purple: #c678dd;
  }
  * { box-sizing: border-box; }
  body { margin: 0; font-family: ui-sans-serif, system-ui, -apple-system, sans-serif;
         background: var(--bg); color: var(--text); height: 100vh; display: flex; flex-direction: column; overflow: hidden; }
  header { background: var(--panel); border-bottom: 1px solid var(--border); padding: 8px 14px;
           display: flex; align-items: center; gap: 10px; flex-wrap: wrap; }
  .logo { font-weight: 700; color: var(--accent); letter-spacing: 0.5px; margin-right: 6px; }
  .badge { padding: 3px 8px; border-radius: 999px; font-size: 12px; font-weight: 700; }
  .badge.run { background: #1c3a2a; color: var(--green); }
  .badge.pause { background: #452227; color: var(--red); }
  .badge.off { background: #2d333b; color: var(--muted); }
  .meta { font-size: 12px; color: var(--muted); font-family: ui-monospace, monospace; }
  .meta b { color: var(--text); }
  button { background: var(--panel2); color: var(--text); border: 1px solid var(--border);
           border-radius: 5px; padding: 4px 10px; font-size: 12px; cursor: pointer; }
  button:hover { border-color: var(--blue); color: #fff; }
  button.primary { background: #1f4b6e; border-color: var(--blue); }
  button.danger { background: #4a1f24; border-color: var(--red); }
  input, select { background: #0c0f14; color: var(--text); border: 1px solid var(--border);
                  border-radius: 4px; padding: 4px 7px; font-size: 12px; font-family: ui-monospace, monospace; }
  main { flex: 1; display: grid; grid-template-columns: 240px 1fr 370px; min-height: 0; }
  .pane { border-right: 1px solid var(--border); display: flex; flex-direction: column; min-height: 0; }
  .pane:last-child { border-right: none; }
  .pane-hdr { background: var(--panel); border-bottom: 1px solid var(--border); padding: 7px 10px;
              font-size: 12px; font-weight: 700; color: var(--muted); text-transform: uppercase;
              display: flex; justify-content: space-between; align-items: center; gap: 6px; }
  .scroll { flex: 1; overflow: auto; padding: 6px; font-family: ui-monospace, SFMono-Regular, Menlo, monospace; font-size: 12px; }
  .worker-row { padding: 5px 7px; border-radius: 4px; cursor: pointer; display: flex; justify-content: space-between;
                border: 1px solid transparent; margin-bottom: 2px; }
  .worker-row:hover { background: var(--panel2); }
  .worker-row.sel { background: #1b2d42; border-color: var(--blue); }
  .worker-row .w-pc { color: var(--yellow); }
  .worker-row .w-wait { color: var(--muted); font-size: 11px; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; max-width: 115px; }
  .tabs { display: flex; gap: 4px; }
  .tab { padding: 3px 9px; border-radius: 4px; cursor: pointer; font-size: 11px; border: 1px solid var(--border); }
  .tab.active { background: #1f4b6e; border-color: var(--blue); color: #fff; }
  .code-line { display: flex; gap: 8px; padding: 2px 6px; border-radius: 3px; line-height: 1.45; cursor: pointer; }
  .code-line:hover { background: #1a212e; }
  .code-line.cur { background: #1f3d2b; }
  .code-line.bp { background: #3b1c22; }
  .pc-col { color: var(--muted); min-width: 56px; user-select: none; }
  .bp-dot { width: 10px; color: var(--red); font-weight: bold; }
  .bytes-col { color: #5c6778; min-width: 58px; }
  .op-col { color: var(--purple); min-width: 82px; font-weight: 600; }
  .arg-col { color: var(--blue); }
  .cmt-col { color: var(--green); }
  .lbl-line { color: var(--yellow); font-weight: 700; margin-top: 6px; padding-left: 16px; }
  .kw { color: var(--purple); font-weight: 600; }
  .fn { color: var(--blue); }
  .num { color: var(--yellow); }
  .subbar { background: var(--panel); border-top: 1px solid var(--border); padding: 7px 10px; display: flex; gap: 6px; flex-wrap: wrap; align-items: center; }
  .section { border-bottom: 1px solid var(--border); display: flex; flex-direction: column; min-height: 0; }
  .right-stack { flex: 1; display: grid; grid-template-rows: 1fr 1fr 180px; min-height: 0; }
  table { width: 100%; border-collapse: collapse; font-size: 11.5px; }
  td, th { padding: 3px 5px; border-bottom: 1px solid #1e2532; text-align: left; }
  th { color: var(--muted); font-weight: 600; }
  .log-line { font-size: 11px; padding: 2px 4px; border-bottom: 1px solid #171c26; color: var(--muted); }
  .log-line.wp { color: var(--yellow); }
  .log-line.bp { color: var(--red); }
</style>
</head>
<body>
<header>
  <span class="logo">FFX ATEL STUDIO</span>
  <span id="stateBadge" class="badge off">CONNECTING</span>
  <span class="meta" id="metaInfo">event=- map=- story=- vsync=-</span>
  <div style="flex:1"></div>
  <button onclick="api('/api/cmd',{cmd:'pause'})">Pause</button>
  <button class="primary" onclick="api('/api/cmd',{cmd:'continue'})">Continue</button>
  <button onclick="api('/api/cmd',{cmd:'step',count:1})">Step Op</button>
  <button onclick="api('/api/cmd',{cmd:'step_frame',count:1})">Step Frame</button>
  <button id="traceBtn" onclick="toggleTrace()">Trace: OFF</button>
  <button onclick="api('/api/cmd',{cmd:'reload',path:''})">Reload Event</button>
  <input id="jumpInput" size="5" placeholder="event" value="115">
  <button onclick="jumpEvent()">Jump</button>
</header>
<main>
  <div class="pane">
    <div class="pane-hdr"><span>Workers (<span id="workerCount">0</span>)</span><button onclick="refreshAll()">↻</button></div>
    <div class="scroll" id="workersList"></div>
  </div>
  <div class="pane">
    <div class="pane-hdr">
      <span>Worker #<span id="selWorkerLabel">0</span></span>
      <div class="tabs">
        <span id="tabDec" class="tab active" onclick="setMode('dec')">Decompiled C</span>
        <span id="tabDis" class="tab" onclick="setMode('dis')">Disassembly</span>
      </div>
    </div>
    <div class="scroll" id="codeView"></div>
    <div class="subbar">
      <span style="font-size:11px;color:var(--muted)">Patch:</span>
      <input id="patchOff" size="7" placeholder="0x0000">
      <input id="patchHex" size="10" placeholder="hex">
      <button onclick="applyPatch()">Patch RAM</button>
      <span style="font-size:11px;color:var(--muted);margin-left:6px">Const:</span>
      <select id="constKind"><option value="float">float</option><option value="int">int</option></select>
      <input id="constIdx" size="4" placeholder="idx">
      <input id="constVal" size="7" placeholder="value">
      <button onclick="patchConst()">Set</button>
      <span style="font-size:11px;color:var(--muted);margin-left:6px">Hot-Reload:</span>
      <input id="reloadPath" size="14" placeholder="/path/code.bin">
      <button onclick="hotReload()">Load</button>
    </div>
  </div>
  <div class="pane right-stack">
    <div class="section">
      <div class="pane-hdr">
        <span>Variables</span>
        <div>
          <select id="varBank" onchange="refreshVars()">
            <option value="save">save</option>
            <option value="common">common</option>
            <option value="share">share</option>
            <option value="private">private</option>
            <option value="flags">flags</option>
          </select>
          <select id="varWidth" onchange="refreshVars()">
            <option value="2">u16</option>
            <option value="1">u8</option>
            <option value="4">i32</option>
          </select>
        </div>
      </div>
      <div class="scroll" id="varsView"></div>
    </div>
    <div class="section">
      <div class="pane-hdr">
        <span>Breakpoints & Watchpoints</span>
        <button class="danger" onclick="clearAllStops()">Clear All</button>
      </div>
      <div class="scroll" id="bpWpView"></div>
      <div class="subbar">
        <select id="wpBank"><option>save</option><option>common</option><option>share</option><option>private</option><option>mem</option></select>
        <input id="wpOff" size="7" placeholder="0x0000">
        <select id="wpWidth"><option value="2">u16</option><option value="1">u8</option><option value="4">i32</option></select>
        <button onclick="addWatch()">+ Watch</button>
      </div>
    </div>
    <div class="section">
      <div class="pane-hdr"><span>Live Events & Trace</span><button onclick="clearLog()">Clear</button></div>
      <div class="scroll" id="eventLog"></div>
    </div>
  </div>
</main>
<script>
let selWorker = 0, selCtrl = 0, viewMode = 'dec', traceOn = false, bpMap = {};

async function api(url, body) {
  const opts = body ? { method: 'POST', headers: {'Content-Type':'application/json'}, body: JSON.stringify(body) } : {};
  const r = await fetch(url, opts);
  const d = await r.json();
  if (body) setTimeout(refreshAll, 80);
  return d;
}
function setMode(m) {
  viewMode = m;
  document.getElementById('tabDec').className = 'tab' + (m==='dec'?' active':'');
  document.getElementById('tabDis').className = 'tab' + (m==='dis'?' active':'');
  refreshCode();
}
function selectWorker(c, w) { selCtrl = c; selWorker = w; document.getElementById('selWorkerLabel').textContent = w; refreshCode(); refreshVars(); }
function toggleTrace() { traceOn = !traceOn; api('/api/cmd', {cmd:'trace', enabled: traceOn ? 1 : 0}); }
function jumpEvent() { const ev = parseInt(document.getElementById('jumpInput').value, 0); if (!isNaN(ev)) api('/api/cmd', {cmd:'jump', event_id: ev, entry: 0}); }
async function applyPatch() {
  const off = parseInt(document.getElementById('patchOff').value, 0);
  const hex = document.getElementById('patchHex').value.trim();
  if (isNaN(off) || !hex) return;
  const r = await api('/api/cmd', {cmd:'patch', ctrl: selCtrl, worker: selWorker, offset: off, bytes: hex});
  appendLog(r.ok ? `PATCH +0x${off.toString(16)}: ${r.old_bytes} -> ${r.new_bytes}` : `PATCH ERR: ${r.error}`, 'wp');
}
async function patchConst() {
  const kind = document.getElementById('constKind').value;
  const idx = parseInt(document.getElementById('constIdx').value, 0);
  const val = parseFloat(document.getElementById('constVal').value);
  if (isNaN(idx) || isNaN(val)) return;
  const r = await api('/api/cmd', {cmd:'patch_const', ctrl: selCtrl, worker: selWorker, kind, index: idx, value: val});
  appendLog(r.ok ? `CONST ${kind}[${idx}]: ${r.old_value} -> ${r.value}` : `CONST ERR: ${r.error}`, 'wp');
}
async function hotReload() {
  const path = document.getElementById('reloadPath').value.trim();
  const r = await api('/api/cmd', {cmd:'reload', ctrl: selCtrl, worker: selWorker, path});
  appendLog(r.ok ? `RELOAD (${r.mode}): ${JSON.stringify(r)}` : `RELOAD ERR: ${r.error}`, 'wp');
}
async function togglePcBp(pc) {
  if (bpMap[pc]) {
    await api('/api/cmd', {cmd:'bp_del', bp_id: bpMap[pc]});
  } else {
    await api('/api/cmd', {cmd:'bp_add', kind:'pc', value: pc, worker: selWorker, ctrl: selCtrl});
  }
  refreshStops();
}
async function addWatch() {
  const bank = document.getElementById('wpBank').value;
  const off = parseInt(document.getElementById('wpOff').value, 0);
  const width = parseInt(document.getElementById('wpWidth').value, 10);
  if (isNaN(off)) return;
  await api('/api/cmd', {cmd:'watch_add', bank, offset: off, width, ctrl: selCtrl, worker: selWorker});
  refreshStops();
}
async function watchQuick(bank, off, width) {
  await api('/api/cmd', {cmd:'watch_add', bank, offset: off, width, ctrl: selCtrl, worker: selWorker});
  refreshStops();
}
async function editVar(bank, idx, width, cur) {
  const nv = prompt(`Set ${bank}[0x${idx.toString(16)}] (width=${width}):`, cur);
  if (nv === null) return;
  const val = parseInt(nv, 0);
  if (!isNaN(val)) await api('/api/cmd', {cmd:'setvar', bank, index: idx, value: val, width, worker: selWorker});
  refreshVars();
}
async function clearAllStops() {
  await api('/api/cmd', {cmd:'bp_del', bp_id:'all'});
  await api('/api/cmd', {cmd:'watch_del', watch_id:'all'});
  refreshStops();
}
function clearLog() { document.getElementById('eventLog').innerHTML = ''; }
function appendLog(txt, cls='') {
  const el = document.getElementById('eventLog');
  const div = document.createElement('div');
  div.className = 'log-line ' + cls;
  div.textContent = txt;
  el.prepend(div);
  while (el.children.length > 120) el.removeChild(el.lastChild);
}
function esc(s) { return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;'); }
function highlightC(code) {
  return esc(code)
    .replace(/\b(if|goto|return|halt|halt_all|wait_signal)\b/g, '<span class="kw">$1</span>')
    .replace(/\b([A-Za-z_][A-Za-z0-9_]*)\s*(?=\()/g, '<span class="fn">$1</span>')
    .replace(/\b(0x[0-9A-Fa-f]+|\d+f?)\b/g, '<span class="num">$1</span>');
}

async function refreshStatusAndWorkers() {
  const d = await api('/api/state');
  const badge = document.getElementById('stateBadge');
  if (!d.ok) { badge.textContent = 'DISCONNECTED'; badge.className = 'badge off'; return; }
  const st = d.status;
  badge.textContent = st.paused ? `PAUSED (${st.pause_reason})` : 'RUNNING';
  badge.className = 'badge ' + (st.paused ? 'pause' : 'run');
  traceOn = !!st.trace;
  document.getElementById('traceBtn').textContent = 'Trace: ' + (traceOn ? 'ON' : 'OFF');
  const evName = d.event_name ? ` (${d.event_name})` : '';
  document.getElementById('metaInfo').innerHTML =
    `event=<b>${st.event_id}${evName}</b> map=<b>${st.map_id}</b> story=<b>${st.story_progress}</b> vsync=<b>${st.vsync}</b>`;

  const wl = document.getElementById('workersList');
  const ws = (d.workers && d.workers.workers) || [];
  document.getElementById('workerCount').textContent = ws.length;
  wl.innerHTML = ws.map(w => `
    <div class="worker-row ${w.worker===selWorker && w.ctrl===selCtrl ? 'sel':''}" onclick="selectWorker(${w.ctrl},${w.worker})">
      <span>#${w.worker} <span class="w-pc">0x${(w.pc>=0?w.pc:0).toString(16).toUpperCase().padStart(4,'0')}</span></span>
      <span class="w-wait">${esc(w.wait_name || '')}</span>
    </div>`).join('');

  for (const ev of (d.events || [])) {
    if (ev.event === 'watchpoint') {
      appendLog(`WATCH #${ev.watch_id} ${ev.bank}[0x${ev.offset.toString(16)}]: ${ev.old} -> ${ev.new} (w=${ev.worker} pc=0x${(ev.pc||0).toString(16)})`, 'wp');
    } else if (ev.event === 'paused') {
      appendLog(`PAUSED (${ev.reason}) ctrl=${ev.ctrl} w=${ev.worker} pc=0x${(ev.pc||0).toString(16)}`, 'bp');
    } else if (ev.event === 'trace') {
      appendLog(`TRACE ${ev.kind} w=${ev.worker||'-'} ${ev.func_name || ('ev='+ev.event_id)}`, '');
    }
  }
}

async function refreshCode() {
  const d = await api(`/api/code?ctrl=${selCtrl}&worker=${selWorker}&mode=${viewMode}`);
  const el = document.getElementById('codeView');
  if (!d.ok) { el.innerHTML = `<div style="color:var(--muted);padding:10px">${esc(d.error||'unavailable')}</div>`; return; }
  if (viewMode === 'dec') {
    el.innerHTML = (d.lines || []).map(l => {
      const lbl = l.label ? `<div class="lbl-line">${esc(l.label)}:</div>` : '';
      const hasBp = !!bpMap[l.pc];
      const cls = 'code-line' + (l.is_pc ? ' cur' : '') + (hasBp ? ' bp' : '');
      const cmt = l.comment ? `<span class="cmt-col">// ${esc(l.comment)}</span>` : '';
      return lbl + `<div class="${cls}" onclick="togglePcBp(${l.pc})"><span class="bp-dot">${hasBp?'●':''}</span><span class="pc-col">0x${l.pc.toString(16).toUpperCase().padStart(4,'0')}</span><span>${highlightC(l.code)} ${cmt}</span></div>`;
    }).join('');
  } else {
    el.innerHTML = (d.instructions || []).map(i => {
      const hasBp = !!bpMap[i.pc];
      const cls = 'code-line' + (i.is_pc ? ' cur' : '') + (hasBp ? ' bp' : '');
      return `<div class="${cls}" onclick="togglePcBp(${i.pc})"><span class="bp-dot">${hasBp?'●':''}</span><span class="pc-col">0x${i.pc.toString(16).toUpperCase().padStart(4,'0')}</span><span class="bytes-col">${esc(i.bytes)}</span><span class="op-col">${esc(i.op_name)}</span><span class="arg-col">${esc(i.arg_str)}</span></div>`;
    }).join('');
  }
}

async function refreshVars() {
  const bank = document.getElementById('varBank').value;
  const width = document.getElementById('varWidth').value;
  const d = await api(`/api/vars?bank=${bank}&width=${width}&worker=${selWorker}`);
  const el = document.getElementById('varsView');
  if (!d.ok) { el.innerHTML = `<div style="color:var(--muted)">${esc(d.error||'unavailable')}</div>`; return; }
  const rows = (d.items || []).map(v => `
    <tr>
      <td>0x${v.offset.toString(16).toUpperCase().padStart(3,'0')}</td>
      <td style="color:var(--accent)">${esc(v.name||'')}</td>
      <td><b>${v.value}</b> <span style="color:var(--muted)">(0x${(v.value>>>0).toString(16).toUpperCase()})</span></td>
      <td>
        <button onclick="editVar('${bank}',${v.index},${width},${v.value})">Edit</button>
        <button onclick="watchQuick('${bank}',${v.offset},${width})">W</button>
      </td>
    </tr>`).join('');
  el.innerHTML = `<table><tr><th>Off</th><th>Symbol</th><th>Value</th><th></th></tr>${rows}</table>`;
}

async function refreshStops() {
  const d = await api('/api/stops');
  bpMap = {};
  const bps = (d.bps && d.bps.breakpoints) || [];
  const wps = (d.wps && d.wps.watches) || [];
  for (const b of bps) if (b.kind === 'pc') bpMap[b.value] = b.id;
  const bpRows = bps.map(b => `<tr><td>BP #${b.id}</td><td>${b.kind} 0x${b.value.toString(16).toUpperCase()}</td><td>hits=${b.hits}</td><td><button onclick="api('/api/cmd',{cmd:'bp_del',bp_id:${b.id}})">×</button></td></tr>`).join('');
  const wpRows = wps.map(w => `<tr><td style="color:var(--yellow)">WP #${w.id}</td><td>${w.bank}[0x${w.offset.toString(16).toUpperCase()}] w=${w.width}</td><td>val=${w.value} (${w.hits})</td><td><button onclick="api('/api/cmd',{cmd:'watch_del',watch_id:${w.id}})">×</button></td></tr>`).join('');
  document.getElementById('bpWpView').innerHTML = `<table>${bpRows}${wpRows || (!bpRows ? '<tr><td style="color:var(--muted)">No breakpoints or watchpoints</td></tr>':'')}</table>`;
}

async function refreshAll() {
  await refreshStatusAndWorkers();
  await refreshStops();
  await refreshCode();
  await refreshVars();
}

refreshAll();
setInterval(() => { refreshStatusAndWorkers(); refreshStops(); }, 1000);
</script>
</body>
</html>
"""


class StudioBridge:
    def __init__(self, host: str, port: int):
        self.host = host
        self.port = port
        self.lock = threading.Lock()
        self.client: AtelClient = AtelClient(host, port)
        self.events = []

    def ensure_connected(self):
        if self.client.sock is None:
            self.client.connect(wait_seconds=2.0)

    def call(self, cmd: str, **kwargs):
        with self.lock:
            try:
                self.ensure_connected()
                res = self.client.call(cmd, **kwargs)
                self._drain_events_locked()
                return res
            except Exception as e:
                self.client.close()
                return {"ok": False, "error": str(e)}

    def _drain_events_locked(self):
        while True:
            try:
                ev = self.client.events.get_nowait()
                if ev.get("event") == "trace" and ev.get("kind") == "native":
                    ev["func_name"] = format_native(ev.get("func", 0))
                self.events.append(ev)
                if len(self.events) > 200:
                    self.events = self.events[-200:]
            except Exception:
                break

    def pop_events(self):
        with self.lock:
            self._drain_events_locked()
            out = list(self.events)
            self.events.clear()
            return out


def make_handler(bridge: StudioBridge):
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, fmt, *args):
            return

        def _send_json(self, obj, code=200):
            raw = json.dumps(obj).encode("utf-8")
            self.send_response(code)
            self.send_header("Content-Type", "application/json")
            self.send_header("Content-Length", str(len(raw)))
            self.end_headers()
            self.wfile.write(raw)

        def do_GET(self):
            parsed = urllib.parse.urlparse(self.path)
            qs = urllib.parse.parse_qs(parsed.query)
            if parsed.path in ("/", "/index.html"):
                raw = HTML_PAGE.encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(raw)))
                self.end_headers()
                self.wfile.write(raw)
                return

            if parsed.path == "/api/state":
                st = bridge.call("status")
                if not st.get("ok"):
                    self._send_json(st)
                    return
                wk = bridge.call("workers", ctrl=-1)
                if wk.get("ok"):
                    for w in wk.get("workers", []):
                        wf = w.get("wait_func", -1)
                        w["wait_name"] = ATEL_NATIVES.get(wf, f"0x{wf:04X}") if wf >= 0 else ""
                ev_id = st.get("event_id", -1)
                self._send_json({
                    "ok": True,
                    "status": st,
                    "event_name": KNOWN_EVENTS.get(ev_id, ""),
                    "workers": wk,
                    "events": bridge.pop_events(),
                })
                return

            if parsed.path == "/api/code":
                ctrl = int(qs.get("ctrl", ["0"])[0])
                worker = int(qs.get("worker", ["0"])[0])
                mode = qs.get("mode", ["dec"])[0]
                res = bridge.call("disasm", ctrl=ctrl, worker=worker, count=64, pc=-1)
                if not res.get("ok"):
                    self._send_json(res)
                    return
                ins_list = res.get("instructions", [])
                if mode == "dec":
                    lines = decompile_instructions(ins_list, ATEL_NATIVES)
                    self._send_json({"ok": True, "lines": lines, "pc": res.get("pc", 0)})
                else:
                    for i in ins_list:
                        op = i["op"]
                        i["op_name"] = ATEL_OPCODES.get(op, f"OP_{op:02X}")
                        arg = i.get("arg", 0)
                        if not i.get("has_arg"):
                            i["arg_str"] = ""
                        elif op in (0x35, 0x58):
                            i["arg_str"] = format_native(arg)
                        elif "jump_target" in i:
                            i["arg_str"] = f"L_{i['jump_target']:04X}"
                        elif "const_int" in i:
                            i["arg_str"] = f"{i['const_int']} (0x{i['const_int'] & 0xFFFFFFFF:X})"
                        elif "const_float" in i:
                            i["arg_str"] = f"{i['const_float']}f"
                        else:
                            i["arg_str"] = f"0x{arg:04X}"
                    self._send_json({"ok": True, "instructions": ins_list, "pc": res.get("pc", 0)})
                return

            if parsed.path == "/api/vars":
                bank = qs.get("bank", ["save"])[0]
                width = int(qs.get("width", ["2"])[0])
                worker = int(qs.get("worker", ["0"])[0])
                res = bridge.call("vars", bank=bank, start=0, count=48, width=width, worker=worker)
                if not res.get("ok"):
                    self._send_json(res)
                    return
                items = []
                for idx, val in enumerate(res.get("values", [])):
                    off = idx * width
                    items.append({
                        "index": idx,
                        "offset": off,
                        "value": val,
                        "name": KNOWN_SYMBOLS.get((bank, off), ""),
                    })
                self._send_json({"ok": True, "items": items})
                return

            if parsed.path == "/api/stops":
                bps = bridge.call("bp_list")
                wps = bridge.call("watch_list")
                self._send_json({"ok": True, "bps": bps, "wps": wps})
                return

            self._send_json({"ok": False, "error": "not found"}, 404)

        def do_POST(self):
            length = int(self.headers.get("Content-Length", "0"))
            body = self.rfile.read(length) if length > 0 else b"{}"
            try:
                data = json.loads(body.decode("utf-8"))
            except Exception:
                self._send_json({"ok": False, "error": "invalid json"}, 400)
                return
            cmd = data.pop("cmd", "")
            if not cmd:
                self._send_json({"ok": False, "error": "missing cmd"}, 400)
                return
            self._send_json(bridge.call(cmd, **data))

    return Handler


def main() -> int:
    ap = argparse.ArgumentParser(description="FFX ATEL Studio Web GUI")
    ap.add_argument("--host", default="127.0.0.1", help="ATEL debug server host (default: 127.0.0.1)")
    ap.add_argument("--port", type=int, default=19999, help="ATEL debug server port (default: 19999)")
    ap.add_argument("--web-port", type=int, default=19998, help="HTTP port for ATEL Studio UI (default: 19998)")
    ap.add_argument("--open", action="store_true", help="Automatically open ATEL Studio in the default browser")
    args = ap.parse_args()

    bridge = StudioBridge(args.host, args.port)
    srv = ThreadingHTTPServer(("127.0.0.1", args.web_port), make_handler(bridge))
    url = f"http://127.0.0.1:{args.web_port}/"
    print(f"FFX ATEL Studio running at {url} (connected to {args.host}:{args.port})", flush=True)
    if args.open:
        threading.Timer(0.4, lambda: webbrowser.open(url)).start()
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        srv.server_close()
        bridge.client.close()
    return 0


if __name__ == "__main__":
    sys.exit(main())
