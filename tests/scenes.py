#!/usr/bin/env python3
"""Boot each disc event, field map and encounter in isolation.

python3 tests/scenes.py build_opt/ffx --disc build/disc.iso --jobs 12 --log /tmp/scenes
Add --card PATH to reuse a lodge card from save_load.py --save-card PATH.
With no card, run the save test once. Only temporary copies are used in game.
"""
import argparse
import collections
import concurrent.futures
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
KINDS = ('event', 'map', 'battle')
START = 2050
NORMAL = {'DMA to the GIF: nothing is drawn', 'DMA to VIF1: nothing is drawn', 'MFIFO to VIF1: nothing is drawn',
          'sceGsExecStoreImage: reading GS memory gives black', 'hdd0: and pfs0:: there is no hard disk',
          'sound driver: calls are accepted, nothing is played', 'sceSifSetDma: sound data is dropped'}


def inventory(text):
    ids = {kind: re.findall(r'\] disc ' + kind + r' (\d+)', text) for kind in KINDS}
    scenes = set(re.findall(r'\] disc scene (\d+)', text))
    slots = re.findall(r'\] disc battle (\d+) file (\d+) slot .*? resolved (\d)', text)
    # File 0 is absent. File 1 is the special startup scene in field zero.
    if ({slot[1] for slot in slots} - {'0'} != scenes or
            [(label, file) for label, file, ok in slots if not int(ok)] != [('0', '0'), ('1', '1')]):
        raise ValueError('unaccounted encounter files or labels')
    ids['battle'].remove('0')
    for kind, count in zip(KINDS, (320, 311, 862)):
        if len(set(ids[kind])) != count or len(ids[kind]) != count:
            raise ValueError(f'unexpected PAL {kind} inventory: {len(ids[kind])}')
    return ids


def classify(key, code, text, end):
    ready = re.search(r'\[ffx (\d+)\] probe ready ' + key + r' event (\d+) map (\d+) loaded (\d) frame (\d+)', text)
    last = re.search(r'\[ffx (\d+)\] frames (\d+), vertical blanks (\d+)', text)
    stubs = sorted(set(re.findall(r'\] stub: (.+)', text)) - NORMAL)
    stack = [x for x in re.findall(r'^\d+ +\S+ +0x\S+ (\S+) \+', text, re.M) if x not in ('crash', '_sigtramp')]
    if re.search(r"heap (?:is broken|reports an error)|heap's first free", text):
        result = 'heap'
    elif code == 'timeout' or '] hang:' in text:
        result = 'hang'
    elif code:
        result = 'crash/' + (stack[0] if stack else str(code))
    elif not last or int(last[3]) != end or 'stop: the requested number of vertical blanks' not in text:
        result = 'early-stop'
    elif not ready:
        result = 'not-ready'
    elif int(last[2]) <= int(ready[5]) or int(last[1]) - int(ready[1]) < 150:
        result = 'short'
    elif key.startswith('event:') and ready[3] not in ('0', '65535') and ready[4] != '1':
        result = 'map-missing'
    else:
        result = 'ok'
    if stubs:
        result += '/stub/' + '+'.join(s.split(':')[0].replace(' ', '-') for s in stubs)
    return (key, result, code, ready[1] if ready else '-', ready[3] if ready else '-',
            ' < '.join(stack[:4]), ' | '.join(stubs))


def sweep(args, root):
    log = args.log or root / 'logs'
    log.mkdir(exist_ok=True, parents=True)
    card = args.card or root / 'lodge'
    if not args.card:
        subprocess.run([sys.executable, HERE / 'save_load.py', args.program, '--disc', args.disc,
                        '--save-card', card], check=True)
    pad = root / 'start.pad'
    pad.write_text('1400 4 START\n1610 4 CROSS EVERY=60 UNTIL=1800\n')
    end = START + args.time

    def run(key):
        path = log / (key.replace(':', '-') + '.log')
        with tempfile.TemporaryDirectory(dir=root) as work, path.open('wb') as output:
            copy = Path(work) / 'card'
            shutil.copytree(card, copy)
            cmd = [args.program, '--disc', args.disc, '--clock', '20260101120000', '--pad', pad,
                   '--card', copy, '--sound', 'null', '--check-heap', '--hang', '6', '--vsyncs', str(end),
                   '--probe-at', str(START), '--probe', key]
            try:
                code = subprocess.run(cmd, stdout=output, stderr=subprocess.STDOUT, timeout=args.timeout).returncode
            except subprocess.TimeoutExpired:
                code = 'timeout'
        text = path.read_text(errors='replace')
        if key == 'list':
            if code or 'event 60, map 77, battle status 0' not in text or 'probe files' not in text:
                sys.exit(f'could not inventory disc from lodge, see {path}\n{text[-1000:]}')
            return inventory(text)
        return classify(key, code, text, end)

    ids = run('list')
    keys = [kind + ':' + n for kind in KINDS for n in ids[kind]]
    if args.only:
        unknown = set(args.only) - set(keys)
        if unknown:
            sys.exit(f'unknown probes: {sorted(unknown)}')
        keys = [x for x in keys if x in args.only]
    expected = {}
    if args.expect:
        for line in args.expect.read_text().splitlines():
            if line and not line.startswith('#'):
                name, result, reason = line.split(maxsplit=2)
                expected[name] = result
    bad = 0
    counts = collections.Counter()
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool, (log / 'results.tsv').open('w') as out:
        for kind in KINDS:
            for row in pool.map(run, [key for key in keys if key.startswith(kind + ':')]):
                key, result = row[:2]
                counts[kind, result] += 1
                print(*row, sep='\t', file=out, flush=True)
                if result != expected.get(key, 'ok'):
                    print(key, result, 'expected', expected.get(key, 'ok'), flush=True)
                    bad += 1
    for (kind, result), count in sorted(counts.items()):
        print(kind, result, count)
    print(len(keys), 'probes,', bad, 'unexpected')
    return int(bool(bad))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('program')
    parser.add_argument('--disc', default=os.environ.get('FFX_DISC'))
    parser.add_argument('--card', type=Path)
    parser.add_argument('--jobs', type=int, default=6)
    parser.add_argument('--time', type=int, default=1200, help='vertical blanks to run from the request')
    parser.add_argument('--timeout', type=int, default=30)
    parser.add_argument('--log', type=Path)
    parser.add_argument('--expect', type=Path)
    parser.add_argument('--only', nargs='+', help='e.g. event:84 map:85 battle:2097152')
    args = parser.parse_args()
    if not args.disc or not Path(args.disc).is_file():
        print('skipped: no disc image (FFX_DISC)')
        return 77
    with tempfile.TemporaryDirectory() as work:
        return sweep(args, Path(work))


if __name__ == '__main__':
    sys.exit(main())
