#!/usr/bin/env python3
"""PAL field and Blitzball menus. Use a copy of the lodge card made by save_load.py --save-card."""
import argparse
import concurrent.futures
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

START = '1400 4 START\n1610 4 CROSS EVERY=60 UNTIL=1800\n'
# Order on screen with all party members. Values are TK_MENU_* bits.
OPTIONS = {'grid': 19, 'item': 3, 'ability': 2, 'overdrive': 21, 'equip': 4, 'status': 6,
           'aeons': 7, 'formation': 1, 'customise': 9, 'config': 10, 'help': 11}
PLAYERS = ('Tidus', 'Yuna', 'Auron', 'Wakka', 'Kimahri', 'Lulu', 'Rikku')
BLITZ = {0: 'Spira League', 2: 'Luca Goers', 3: 'Blitzball Tutorial', 4: 'Team Data'}


def cases():
    for index, (option, bit) in enumerate(OPTIONS.items()):
        for slot in range(7) if option == 'grid' else [int(option == 'ability')]:
            name = PLAYERS[slot] if option == 'grid' else option
            player = (0, 1, 2, 4, 3, 5, 6)[slot] if option == 'grid' else -1
            keys = [(3450, 'TRIANGLE')] + [(3700 + 25 * j, 'DOWN') for j in range(index)]
            keys.append((4040, 'CROSS'))
            if option in ('grid', 'ability', 'overdrive', 'equip', 'status', 'formation'):
                keys.extend((4120 + 30 * j, 'DOWN') for j in range(slot))
                keys.append((4380, 'CROSS'))
            if option == 'formation':
                keys.extend([(4470, 'DOWN'), (4560, 'CROSS')])
            keys.extend([(5040, 'CIRCLE'), (5190, 'CROSS' if option == 'grid' else 'CIRCLE')])
            checks = ['probe ready event:322 event 322 map 580 loaded 1', 'probe menu 2 grid -1 scenario 3205 party 0 1 2']
            if option == 'formation':
                checks.append('probe menu 0 grid -1 scenario 3205 party 1 0 2')
            else:
                checks.extend([f'probe menu {1 << bit:x} grid {player} scenario 3205', 'probe menu 2 grid -1'])
            yield name, 322, keys, checks, 4930, 5555
    for index, title in BLITZ.items():
        keys = [(2340 + 40 * j, 'DOWN') for j in range(index)] + [(2620, 'CROSS')]
        yield f'blitz-{index}', 347, keys, ['probe ready event:347', 'League/', 'PRIZES/', title], 3180, 3195


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('program')
    parser.add_argument('--card', type=Path, required=True)
    parser.add_argument('--disc', default=os.environ.get('FFX_DISC'))
    parser.add_argument('--log', type=Path, required=True)
    parser.add_argument('--jobs', type=int, default=4)
    parser.add_argument('--renderer', choices=('null', 'soft', 'gs'), default='null')
    args = parser.parse_args()
    if not args.disc:
        parser.error('specify --disc or FFX_DISC')
    args.log.mkdir(parents=True, exist_ok=True)

    def run(case):
        name, event, keys, checks, shot, end = case
        with tempfile.TemporaryDirectory() as temp:
            pad, card = Path(temp) / 'keys.pad', Path(temp) / 'card'
            shutil.copytree(args.card, card)
            pad.write_text(START + ''.join(f'{at} 5 {key}\n' for at, key in keys))
            cmd = [args.program, '--disc', args.disc, '--card', card, '--clock', '20260101120000',
                   '--sound', 'null', '--renderer', args.renderer, '--check-heap', '--pad', pad,
                   '--probe', f'event:{event}', '--vsyncs', str(end)]
            if event == 322:
                cmd.append('--probe-party')
            if args.renderer != 'null':
                cmd.extend(['--sparse', '--screenshot', str(shot), args.log / f'{name}.png'])
            log = args.log / f'{name}.log'
            with log.open('wb') as out:
                code = subprocess.run(cmd, stdout=out, stderr=subprocess.STDOUT, timeout=180).returncode
            text = log.read_text(errors='replace')
            if code or re.search(r"heap (?:is broken|reports an error)|heap's first free|\] hang:", text):
                return f'{name} failed, see {log}'
            for step in checks + [f'[ffx {end}] stop: the requested number of vertical blanks']:
                _, found, text = text.partition(step)
                if not found:
                    return f'{name} missing {step}'
        return None

    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(run, cases()))
    errors = list(filter(None, results))
    for error in errors:
        print(error)
    print(f'{len(results)} menu cases, {len(errors)} failures')
    return int(bool(errors))


if __name__ == '__main__':
    raise SystemExit(main())
