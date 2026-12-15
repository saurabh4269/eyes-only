#!/usr/bin/env python3
"""Capture the instrument cluster from its bundled recording. See CAPTURE.md."""
# SPDX-License-Identifier: Apache-2.0
import argparse
import json
import os
from pathlib import Path
import re
import runpy
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
SCENES = ['calm', 'drowsy', 'distracted', 'before', 'offline', 'independent',
          'restarted', 'unavailable', 'naive', 'secure', 'combined']
CHROME = os.getenv('CHROME') or shutil.which('chromium') or shutil.which('google-chrome') or (
    '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome')


def sample(variant, ref):
    """Preserve feed order and the fields the cluster needs, without guest timings."""
    path = f'results/{variant}-events.jsonl'
    raw = (subprocess.check_output(['git', 'show', f'{ref}:{path}'], cwd=ROOT).decode()
           if ref else (ROOT / path).read_text())
    events = [json.loads(row) for row in raw.splitlines() if row.strip()]
    if not any(e['line'] == 'HARNESS DONE' for e in events):
        sys.exit(f'Incomplete {variant} run. Keeping the existing recording.')
    result = []
    for event in events:
        line = event['line']
        if event['src'] == 'cluster' and line.startswith('CLUSTER SHOW '):
            line = re.sub(r' t=[0-9.]+', '', line).split(' msg=')[0]
        elif re.match(r'^(ATTACK|SHELL) ', line):
            line = ' '.join(line.split()[:3])
        elif line.startswith('HARNESS: attacks as infotainment'):
            line = 'HARNESS: attacks as infotainment'
        elif line.startswith('HARNESS: exfiltration attempts'):
            line = 'HARNESS: exfiltration attempts'
        elif 'IVI| now playing' in line:
            line = line[line.index('IVI|'):]
            if result and result[-1]['line'] == line:
                continue
        elif not re.match(r"^(warnd: serving|HARNESS: world:|slm: Component |PEEK: uid=|TEST |ADV camd_dead_while_ivi_dead)", line):
            continue
        if line.startswith('PEEK: uid='):
            line = line.split(' type=')[0]
        if line.startswith(('TEST ', 'ADV ')):
            line = line.split(' (')[0]
        result.append(dict(src=event['src'], line=line))
        if variant == 'naive' and line.startswith('HARNESS: exfiltration'):
            break
        if line.startswith('ADV camd_dead_while_ivi_dead'):
            break
    return result


def refresh(ref):
    data = {v: sample(v, ref) for v in ('secure', 'naive')}
    for name, events in data.items():
        if not any(e['line'].startswith('HARNESS: exfiltration') for e in events):
            sys.exit(f'No end marker for the {name} attacks.')
    (HERE / 'recording.js').write_text(
        '// Selected events from results/{secure,naive}-events.jsonl. Regenerate with capture.py --refresh.\n'
        + 'const recording = ' + json.dumps(data, indent=1, ensure_ascii=False) + ';\n')


def capture(scene):
    out = HERE / 'screenshots' / f'{scene}.png'
    out.parent.mkdir(exist_ok=True)
    url = (HERE / 'index.html').as_uri() + '?scene=' + scene + '&still=1'
    with tempfile.TemporaryDirectory(dir=HERE) as profile:
        shot = Path(profile) / 'capture.png'
        args = [CHROME, '--headless=new', '--disable-gpu', '--hide-scrollbars',
                '--no-first-run', '--disable-background-networking',
                '--force-device-scale-factor=1', '--window-size=1920,1080',
                '--virtual-time-budget=3000', f'--user-data-dir={profile}']
        result = subprocess.run(args + [f'--screenshot={shot}', '--dump-dom', url],
                                capture_output=True, text=True, timeout=45)
        if result.returncode or f'data-ready="{scene}"' not in result.stdout:
            sys.exit(f'{scene} did not render. {result.stderr[-1000:]}\n{result.stdout[-600:]}')
        if not shot.exists() or struct.unpack('>II', shot.read_bytes()[16:24]) != (1920, 1080):
            sys.exit(f'{scene} did not produce a 1920 × 1080 PNG.')
        shot.replace(out)
    print(out)


def mirror(path):
    # The host handler serves basenames from its own directory. Give it a disposable
    # flat view of this UI without changing either the handler or the original UI.
    with tempfile.TemporaryDirectory(dir=HERE) as directory:
        d = Path(directory)
        shutil.copy(ROOT / 'host/mirror.py', d)
        for file in [HERE / 'cluster.js', HERE / 'cluster.css', *HERE.glob('assets/*.*')]:
            (d / file.name).symlink_to(file)
        html = (HERE / 'index.html').read_text().replace(
            '<script defer src="recording.js"></script>', '<script>window.follow = true</script>')
        (d / 'cluster.html').write_text(html)
        sys.argv = [str(d / 'mirror.py'), '--follow', str(path)]
        try:
            runpy.run_path(sys.argv[0], run_name='__main__')
        except KeyboardInterrupt:
            pass


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('scene', nargs='?', choices=SCENES + ['all'])
    parser.add_argument('--refresh', action='store_true', help='update the bundled recording')
    parser.add_argument('--ref', help='read results from this git revision when refreshing')
    parser.add_argument('--follow', type=Path, help='use the existing mirror with a growing JSONL file')
    args = parser.parse_args()
    if args.follow:
        mirror(args.follow)
    elif args.refresh or args.scene:
        if args.refresh:
            refresh(args.ref)
        if args.scene:
            for scene in SCENES if args.scene == 'all' else [args.scene]:
                capture(scene)
    else:
        parser.print_help()
