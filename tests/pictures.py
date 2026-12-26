#!/usr/bin/env python3
"""Compare the PAL picture survey between two programs, renderers or saved surveys.

    python3 tests/pictures.py reference build_opt/ffx --disc build/disc.iso --card CARD --out REPORT
    python3 tests/pictures.py build_opt/ffx build_opt/ffx --right soft --groups menus blitz --card CARD --out REPORT

Needs Pillow. A directory can supply captured groups and a program named ffx for the rest.
See docs/RENDERER.md for the groups and the file names.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

from PIL import Image, ImageChops, ImageDraw

import menus
import scenes

HERE = Path(__file__).resolve().parent
DEFAULT = ('newgame-1x', 'effects-1x', 'blitz', 'menus', 'battles', 'events-1x')
GROUPS = DEFAULT + ('events-16x9', 'events-3x')
# Character shadow passes in 38207488, then every encounter seen using map entry 2.
BATTLES = (38207488, 131079, 131082, 3276800, 3276801, 3342336, 3342337, 4521984,
           *range(14876672, 14876678), 22609920, 25886720, 25886790, 26607626,
           37027840, 37093376, 37224448, *range(38469632, 38469640), 38469642)
LIMIT = 'stop: the requested number of vertical blanks'


@dataclass
class Case:
    name: str
    end: int
    options: tuple = ()
    pad: str = menus.START
    checks: tuple = ()
    shot: int = 0       # zero for a sequence or the disc inventory
    every: int = 0
    first: int = 0
    last: int = 0


def capture(args, program, renderer, case, root, vu1=None):
    log = root / (case.name + '.log')
    folder = log.with_suffix('')
    log.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        pad, card = Path(tmp) / 'keys.pad', Path(tmp) / 'card'
        source = args.menu_card if case.name.startswith(('menus/', 'battles/')) and args.menu_card else args.card
        shutil.copytree(source, card)
        pad.write_text(case.pad)
        cmd = [program, '--disc', args.disc, '--card', card, '--clock', '20260101120000',
               '--pad', pad, '--sound', 'null', '--renderer', renderer, '--check-heap',
               '--aspect', '16:9' if case.name.startswith('events-16x9/') else '4:3',
               '--scale', '3' if case.name.startswith('events-3x/') else '1',
               '--vsyncs', str(case.end), *case.options]
        if vu1:
            cmd.extend(['--vu1', vu1])
        if not case.name.startswith('effects-1x/'):
            cmd.append('--sparse')
        if case.shot:
            cmd.extend(['--screenshot', str(case.shot), folder.with_suffix('.png')])
        if case.every:
            folder.mkdir()
            cmd.extend(['--screenshots', str(case.every), folder])
        with log.open('wb') as out:
            result = subprocess.run(cmd, stdout=out, stderr=subprocess.STDOUT, timeout=args.timeout)
    text = log.read_text(errors='replace')
    if result.returncode or re.search(r"heap (?:is broken|reports an error)|heap's first free|trying soft", text):
        raise ValueError(f'capture failed, see {log}')
    if vu1 == 'check' and 'ffx: 0 VU1 programs differ between blocks and steps' not in text:
        raise ValueError(f'geometry check failed or no check report, see {log}')
    if vu1 == 'native' and not re.search(r'ffx: native \d+ map triangles', text):
        raise ValueError(f'no native geometry report, see {log}')
    if vu1 == 'native' and (' 0 VU1 programs with 0 instructions' not in text or
                            not re.search(r'ffx: native \d+ character vertices', text)):
        raise ValueError(f'incomplete native geometry or interpreter fallback, see {log}')
    # --screenshots also requests frames before --render-from opens the renderer.
    missed = re.findall(r'no picture at vertical blank (\d+)', text)
    if any(int(blank) >= case.first for blank in missed):
        raise ValueError(f'failed screenshot, see {log}')
    for check in case.checks:
        if check not in text:
            raise ValueError(f'missing {check!r}, see {log}')
    if not case.name.startswith('effects-1x/') and f'[ffx {case.end}] {LIMIT}' not in text:
        raise ValueError(f'premature stop, see {log}')
    return text


def cases(groups, events):
    for group in groups:
        if group.startswith('events-'):
            for event in events:
                key = 'event:' + str(event)
                yield Case(f'{group}/{event:03}', 2703, ('--probe', key, '--probe-party'),
                           checks=('probe start ' + key + ' ',), shot=2700)
        elif group == 'battles':
            for battle in BATTLES:
                key = 'battle:' + str(battle)
                yield Case(f'{group}/{battle}', 2703, ('--probe', key),
                           menus.START + '2350 5 CROSS EVERY=36 UNTIL=2700\n',
                           ('probe ready ' + key + ' ', 'battle status: 1\n'), shot=2700)
        elif group == 'effects-1x':
            # These are capture windows, including two known 900-blank cutoffs.
            for letter, start, last, check in (
                ('a', 0, 7050, '[ffx 7070] stop: all effects ran'),
                ('b', 100, 7200, '[ffx 7200] ' + LIMIT),
                ('c', 300, 6150, '[ffx 6159] stop: an effect takes too long'),
                ('d', 500, 6150, '[ffx 6165] stop: an effect takes too long'),
            ):
                yield Case(f'{group}/{letter}', 7200,
                           ('--render-from', '3300', '--probe', 'battle:39387315', '--effect-start', '3400',
                            '--effects', f'{start}-{start + 30}', '--effect-time', '900'),
                           checks=(f'effect {start}:', check), every=50, first=3300, last=last)
        elif group == 'newgame-1x':
            yield Case(group, 36003, pad=(HERE / 'new_game.pad').read_text(), every=1500)
        else:
            if group == 'blitz':
                # Assign all positions, skip techs and marks, play the Spira League match.
                pad = menus.START + '''2700 5 CROSS EVERY=48 UNTIL=3160
3250 5 UP
3310 5 CROSS
3550 5 UP
3600 5 CROSS EVERY=48 UNTIL=5100
'''
                yield Case('blitz/match', 6910, ('--probe', 'event:347'), pad,
                           ('event: 62', 'map: 173', 'Breakthrough'), every=500)
            for name, event, keys, checks, shot, end in menus.cases():
                if (event == 347) != (group == 'blitz'):
                    continue
                pad = menus.START + ''.join(f'{at} 5 {key}\n' for at, key in keys)
                options = ('--probe', f'event:{event}') + (('--probe-party',) if event == 322 else ())
                yield Case(f'{group}/{name}', end, options, pad, tuple(checks), shot)


def pictures(args, source, renderer, case, output, vu1=None):
    group = case.name.split('/')[0]
    if source.is_dir() and (source / group).is_dir():
        root = source
    else:
        root = output
        capture(args, source / 'ffx' if source.is_dir() else source, renderer, case, root, vu1)
    path = root / case.name
    if case.shot:
        image = path.with_suffix('.png')
        return {image.name: image} if image.is_file() else {}
    return {f.name: f for f in path.glob('*.png')}


@dataclass
class Difference:
    name: str
    left: Path
    right: Path
    status: str
    pixels: int = 0
    peak: int = 0
    mean: float = 0


def compare(name, left, right):
    if not left and not right:
        return Difference(name, left, right, 'missing both')
    if not left or not right:
        return Difference(name, left, right, 'missing reference' if not left else 'missing candidate')
    try:
        with Image.open(left) as a, Image.open(right) as b:
            if a.size != b.size:
                return Difference(name, left, right, f'size {a.size} vs {b.size}')
            diff = ImageChops.difference(a.convert('RGB'), b.convert('RGB'))
    except OSError as exc:
        return Difference(name, left, right, str(exc))
    if not diff.getbbox():
        return Difference(name, left, right, 'same')
    r, g, b = diff.split()
    maximum = ImageChops.lighter(ImageChops.lighter(r, g), b)
    size = diff.width * diff.height
    changed = size - maximum.histogram()[0]
    mean = sum((i % 256) * n for i, n in enumerate(diff.histogram())) / (3 * size)
    return Difference(name, left, right, 'changed', changed, maximum.getextrema()[1], mean)


def sheet(path, rows):
    result = Image.new('RGB', (3 * 324, len(rows) * 288), '#16191e')
    pen = ImageDraw.Draw(result)
    for i, row in enumerate(rows):
        y = 288 * i
        pen.text((6, y + 3), f'{row.name}    {row.pixels} pixels    peak {row.peak}    mean {row.mean:.6g}')
        with Image.open(row.left) as a, Image.open(row.right) as b:
            a, b = a.convert('RGB'), b.convert('RGB')
            diff = ImageChops.difference(a, b).point(lambda v: min(255, v * 8))
            for j, (label, image) in enumerate(zip(('Reference', 'Candidate', 'Absolute difference x8'), (a, b, diff))):
                image.thumbnail((320, 250))
                pen.text((j * 324 + 6, y + 20), label, fill='#b9ccdf')
                result.paste(image, (j * 324 + 2, y + 36))
    result.save(path)


def survey(args):
    events = []
    event_groups = [g for g in args.groups if g.startswith('events-')]
    if event_groups:
        saved = next((args.reference / g for g in event_groups if (args.reference / g).is_dir()), None)
        if saved:
            events = sorted(int(p.stem) for p in saved.glob('*.png'))
        else:
            program = args.reference / 'ffx' if args.reference.is_dir() else args.reference
            text = capture(args, program, args.left, Case('list', 2400, ('--probe', 'list')), args.out)
            events = sorted(map(int, scenes.inventory(text)['event']))
        if args.events:
            missing = sorted(set(args.events) - set(events))
            if missing:
                raise ValueError(f'events absent from the reference: {missing}')
            events = args.events
        elif len(set(events)) != 320:
            raise ValueError('expected 320 distinct PAL events')

    def run(case):
        try:
            a = pictures(args, args.reference, args.left, case, args.out / 'left')
            b = pictures(args, args.candidate, args.right, case, args.out / 'right', args.vu1)
            expected = {Path(case.name).name + '.png'} if case.shot else {
                f'{n:06}.png' for n in range(case.first or case.every, (case.last or case.end) + 1, case.every)
            }
            rows = []
            for key in sorted(expected | a.keys() | b.keys()):
                name = case.name if case.shot else case.name + '/' + key
                if key in expected:
                    rows.append(compare(name, a.get(key), b.get(key)))
                else:
                    rows.append(Difference(name, a.get(key), b.get(key), 'unexpected frame'))
            return rows
        except (ValueError, OSError, subprocess.TimeoutExpired) as exc:
            return [Difference(case.name, None, None, str(exc))]

    with ThreadPoolExecutor(args.jobs) as pool:
        rows = [row for batch in pool.map(run, cases(args.groups, events)) for row in batch]
    changed = [r for r in rows if r.status != 'same']
    with (args.out / 'report.tsv').open('w') as out:
        print('scene', 'status', 'pixels', 'peak', 'mean', 'reference', 'candidate', sep='\t', file=out)
        for row in rows:
            print(row.name, row.status, row.pixels, row.peak, row.mean, row.left, row.right, sep='\t', file=out)
    worst = sorted((r for r in changed if r.pixels), key=lambda r: (r.mean, r.peak), reverse=True)
    if worst:
        sheet(args.out / 'worst.png', worst[:12])
    for row in changed:
        print(row.name, row.status, row.pixels, row.peak, row.mean)
    print(f'{len(rows) - len(changed)} identical, {len(worst)} changed, {len(changed) - len(worst)} errors')
    return int(bool(changed))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('reference', type=Path)
    parser.add_argument('candidate', type=Path)
    parser.add_argument('--left', default='gs')
    parser.add_argument('--right', default='gs')
    parser.add_argument('--vu1', choices=('blocks', 'steps', 'check', 'native'), help='geometry for candidate captures')
    parser.add_argument('--disc', default=os.environ.get('FFX_DISC'))
    parser.add_argument('--card', type=Path, help='input card for the survey')
    parser.add_argument('--menu-card', type=Path, help='lodge card for tests/menus.py if --card is the highway')
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--jobs', default=8, type=int)
    parser.add_argument('--timeout', default=360, type=int)
    parser.add_argument('--groups', nargs='+', choices=GROUPS)
    parser.add_argument('--events', nargs='+', type=int, help='select event numbers, implies --groups events-1x by default')
    args = parser.parse_args()
    if not args.groups:
        args.groups = ('events-1x',) if args.events else DEFAULT
    if args.events and (len(set(args.events)) != len(args.events) or not any(g.startswith('events-') for g in args.groups)):
        parser.error('use distinct event numbers and at least one event group with --events')
    if args.jobs < 1 or args.timeout < 1 or len(args.groups) != len(set(args.groups)):
        parser.error('use positive jobs and timeout and distinct groups')
    if args.vu1 and any((args.candidate / group).is_dir() for group in args.groups):
        parser.error('--vu1 requires fresh candidate captures')
    if args.menu_card and not args.menu_card.is_dir():
        parser.error('no such menu card')
    for source in (args.reference, args.candidate):
        if any(not (source / g).is_dir() for g in args.groups):
            if not (source / 'ffx' if source.is_dir() else source).is_file():
                parser.error(f'missing program or picture groups in {source}')
            if not args.disc or not Path(args.disc).is_file() or not args.card or not args.card.is_dir():
                parser.error('capture requires --disc or FFX_DISC, and --card')
    if args.out.exists() and any(args.out.iterdir()):
        parser.error('choose a new or empty output directory')
    args.out.mkdir(exist_ok=True, parents=True)
    try:
        return survey(args)
    except (ValueError, OSError, subprocess.TimeoutExpired) as exc:
        parser.error(str(exc))


if __name__ == '__main__':
    raise SystemExit(main())
