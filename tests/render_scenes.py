#!/usr/bin/env python3
"""Compare gs and soft on the same event frames, or exercise active battles with repeated attacks."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import os
import re
import shutil
import subprocess
import tempfile

import scenes

FRAMES = (2350, 2600, 3050)
BATTLE_END = 2050 + 3 * 60 * 50
START = "1400 4 START\n1610 4 CROSS EVERY=60 UNTIL=1800\n"


def run(args, key, backend, frames, end):
    folder = args.log / key.replace(':', '-')
    folder.mkdir(exist_ok=True)
    path = folder / (backend + '.log')
    with tempfile.TemporaryDirectory() as work:
        card = Path(work) / 'card'
        shutil.copytree(args.card, card)
        pad = Path(work) / 'input.pad'
        pad.write_text(START + (f'2350 5 CROSS EVERY=36 UNTIL={end}\n' if key.startswith('battle:') else ''))
        cmd = [args.program, '--disc', args.disc, '--card', card, '--pad', pad, '--clock', '20260101120000',
               '--sound', 'null', '--renderer', backend, '--check-heap', '--hang', '20', '--vsyncs', str(end),
               '--probe', key, '--probe-at', str(scenes.START), '--sparse']
        for n in frames:
            cmd.extend(['--screenshot', str(n), folder / f'{backend}-{n}.png'])
        with path.open('wb') as output:
            try:
                code = subprocess.run(cmd, stdout=output, stderr=subprocess.STDOUT, timeout=args.timeout).returncode
            except subprocess.TimeoutExpired:
                code = 'timeout'
    text = path.read_text(errors='replace')
    status = scenes.classify(key, code, text, end)[1]
    if 'trying soft' in text:
        status = 'fallback'
    if status.startswith('ok') and any(not (folder / f'{backend}-{n}.png').is_file() for n in frames):
        status = 'missing-picture'
    return status, text


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('program')
    parser.add_argument('--disc', default=os.getenv('FFX_DISC'))
    parser.add_argument('--card', type=Path, required=True)
    parser.add_argument('--log', type=Path, required=True)
    parser.add_argument('--jobs', type=int, default=3)
    parser.add_argument('--timeout', type=int, default=180)
    parser.add_argument('--battles', type=Path, help='select active battles from scenes.py results.tsv')
    parser.add_argument('--only', nargs='+')
    args = parser.parse_args()
    args.log.mkdir(parents=True, exist_ok=True)
    if not args.disc or not Path(args.disc).is_file():
        return 77
    if args.battles:
        keys = [k for k, result, *_ in (l.split('\t') for l in args.battles.read_text().splitlines())
                if k.startswith('battle:') and result == 'ok']
    else:
        status, text = run(args, 'list', 'null', (), 2450)
        keys = ['event:' + i for i in scenes.inventory(text)['event']]
    if args.only:
        if set(args.only) - set(keys):
            parser.error('unknown or inactive selection')
        keys = args.only

    def one(key):
        if args.battles:
            status, text = run(args, key, 'soft', (2650, 4750, 8500, 10900), BATTLE_END)
            hp = len(re.findall(r'\] fighter \d+: \d+ of ', text))
            return key, status, hp, text.count('effect overlay '), int('effect overlay 670' in text)
        gs, _ = run(args, key, 'gs', FRAMES, 3100)
        soft, _ = run(args, key, 'soft', FRAMES, 3100)
        if gs != 'ok' or soft != 'ok':
            return key, gs + ',' + soft
        folder = args.log / key.replace(':', '-')
        scores = []
        for n in FRAMES:
            files = [folder / f'{backend}-{n}.png' for backend in ('gs', 'soft')]
            diff = subprocess.run(['magick', 'compare', '-metric', 'MAE', *files, 'null:'],
                                  capture_output=True, text=True)
            match = re.search(r'\(([0-9.eE+-]+)\)', diff.stderr)
            if diff.returncode not in (0, 1) or not match:
                return key, 'comparison-error', diff.stderr.strip()
            scores.append(float(match[1]))
        return key, 'ok', *scores

    bad = 0
    with ThreadPoolExecutor(args.jobs) as pool, (args.log / 'results.tsv').open('w') as output:
        for row in pool.map(one, keys):
            print(*row, sep='\t', file=output, flush=True)
            if row[1] != 'ok':
                bad += 1
                print(*row, flush=True)
    print(len(keys), 'probes,', bad, 'non-ok')
    return int(bool(bad))


if __name__ == '__main__':
    raise SystemExit(main())
