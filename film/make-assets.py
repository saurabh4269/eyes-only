#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Build every film asset that can be made from the recorded QEMU runs (docs/VIDEO.md).

  python3 film/make-assets.py            # all
  python3 film/make-assets.py --no-video # skip the terminal MP4s

Inputs are only the real run records in results/ (re-run tests/run-all.sh first if the
code changed). Times are found from markers in the logs, never hard-coded, so the stills
stay right when the runs are re-recorded. Writes into film/:
  cluster/  S2..S10 cluster stills (headless Chrome on host/cluster.html in replay mode)
  terminal/ S6/S7 log excerpts (.txt), per-line stills, and an MP4 at reading pace
  audio/    warnd's buzzer patterns re-created from src/warn/out_gpio.c (WAV)
Light work: about 70 headless-Chrome screenshots and two short ffmpeg encodes.
"""
import functools, http.server, json, math, os, re, shutil, struct, subprocess, sys, tempfile, threading, wave

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FILM = os.path.join(ROOT, 'film')
CHROME = os.environ.get('CHROME', '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome')
PORT = 5573          # closed-loop's screenshot port (5570-5579 are ours)
W, H = 1920, 1080


def events(v):
    with open(os.path.join(ROOT, 'results', f'{v}-events.jsonl')) as f:
        return [json.loads(l) for l in f if l.strip()]


def first(evs, pat, after=0.0, src=None):
    r = re.compile(pat)
    for e in evs:
        if e['t'] > after and (src is None or e['src'] == src) and r.search(e['line']):
            return e['t']
    sys.exit(f'marker not found: {pat!r} after {after}')


def state_at(evs, t):
    s = None
    for e in evs:
        if e['t'] > t:
            break
        m = re.search(r'CLUSTER (?:SHOW|TICK) .*state=(\w+)', e['line'])
        if m:
            s = m.group(1)
    return s


def shots():
    """(file, variant, seek time, expected state, what it is for)"""
    s, n = events('secure'), events('naive')
    kill = first(s, r'^HARNESS: kill -9 infotainment')
    cover = first(s, r'^HARNESS: world: scene cover')
    out = [
        ('S2-calm.png', 'secure', first(s, r'state=OK', src='cluster') + 1.5, 'OK', 'beats 1-2: calm cluster'),
        ('S3-drowsy.png', 'secure', first(s, r'SHOW .*state=DROWSY') + 1.2, 'DROWSY', 'beat 3'),
        ('S3b-distracted.png', 'secure', first(s, r'SHOW .*state=DISTRACTED') + 1.2, 'DISTRACTED', 'spare'),
        ('S4a-ivi-alive.png', 'secure', kill - 0.3, 'OK', 'beat 4, before kill -9'),
        ('S4b-ivi-dead.png', 'secure', first(s, r"slm: Component 'ivi'.*terminated", kill) + 1.0, 'OK', 'beat 4, tile greyed, chip DEAD'),
        ('S5-drowsy-ivi-dead.png', 'secure', first(s, r'SHOW .*state=DROWSY', kill) + 1.2, 'DROWSY', 'beat 5'),
        ('S9-unavailable.png', 'secure', first(s, r'SHOW .*state=UNAVAILABLE', cover) + 1.2, 'UNAVAILABLE', 'beat 9, lens covered'),
        ('S8a-naive-end.png', 'naive', n[-1]['t'], None, 'beat 8, ring broken'),
        ('S8b-secure-end.png', 'secure', s[-1]['t'], None, 'beat 8, ring solid; also beat 10'),
    ]
    for f, v, t, want, _ in out:
        got = state_at(s if v == 'secure' else n, t)
        if want and got != want:
            sys.exit(f'{f}: expected {want} at t={t:.2f}, replay says {got}')
    return out


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a):
        pass


def serve():
    h = functools.partial(Quiet, directory=ROOT)
    srv = http.server.ThreadingHTTPServer(('127.0.0.1', PORT), h)
    threading.Thread(target=srv.serve_forever, daemon=True).start()
    return srv


def shot(url, out, budget=6000, transparent=False):
    prof = tempfile.mkdtemp(prefix='cl-film-chrome-')
    try:
        subprocess.run([CHROME, '--headless=new', '--disable-gpu', '--hide-scrollbars', f'--user-data-dir={prof}',
                        f'--window-size={W},{H}', f'--virtual-time-budget={budget}', f'--screenshot={out}']
                       + (['--default-background-color=00000000'] if transparent else []) + [url],
                       check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=60)
    finally:
        shutil.rmtree(prof, ignore_errors=True)
    if not transparent and not os.path.getsize(out) > 20000:
        sys.exit(f'{out}: screenshot looks empty')


# ---------------------------------------------------------------- terminal (S6, S7)
def excerpt(v):
    """The peek run as infotainment root, cut from the real console log."""
    with open(os.path.join(ROOT, 'results', f'{v}-console.log'), errors='replace') as f:
        L = [l.rstrip('\r\n') for l in f]
    i = next(k for k, l in enumerate(L) if l.startswith('HARNESS: attacks as infotainment root'))
    j = next(k for k in range(i, len(L)) if L[k].startswith('PEEK SUMMARY'))
    m = re.search(r'root: (.*?) ?\(visiond=(\d+) warnd=(\d+) camd=(\d+)\)', L[i])
    prefix, vp, wp, cp = m.groups()
    # the command line is image/harness.sh line 99 with this run's pids filled in
    cmd = f'# {prefix + " " if prefix else ""}/proc/boot/peek -v {vp} -w {wp} -c {cp} --phys-mb 480'
    out = [cmd]
    for l in L[i + 1:j + 1]:
        # licence 4.6(i) care: no timing figures in the film, even of our own mock camera
        l = re.sub(r'(froze the camera feed) for [0-9.]+ s', r'\1', l)
        out.append(l)
    return out


def pace(lines, k):
    """Same reading pace as terminal.html's delay(), in seconds."""
    l, nxt = lines[k], lines[k + 1] if k + 1 < len(lines) else None
    if re.match(r'^\s+[|+]', l):
        return 3.0 if re.match(r'^\s+\+', l) and nxt is not None and not re.match(r'^\s+[|+]', nxt) else 0.18
    if 'cam_open' in l:
        return 1.4
    if l.startswith('# '):
        return 1.2
    if l.startswith('PEEK SUMMARY'):
        return 4.0
    return 0.42


def terminal(video):
    d = os.path.join(FILM, 'terminal')
    os.makedirs(d, exist_ok=True)
    for v, name in (('naive', 's6-naive-face'), ('secure', 's7-secure-denied')):
        lines = excerpt(v)
        with open(os.path.join(d, name + '.txt'), 'w') as f:
            f.write('\n'.join(lines) + '\n')
        fr = os.path.join(d, name + '-frames')
        shutil.rmtree(fr, ignore_errors=True)
        os.makedirs(fr)
        url = f'http://127.0.0.1:{PORT}/film/terminal.html?src=terminal/{name}.txt'
        for k in range(1, len(lines) + 1):
            shot(f'{url}&n={k}', os.path.join(fr, f'{k:03d}.png'), budget=1500)
        shutil.copy(os.path.join(fr, f'{len(lines):03d}.png'), os.path.join(d, name + '-final.png'))
        if 'naive' in v:  # the hold frame: the face complete
            k = max(i for i, l in enumerate(lines) if re.match(r'^\s+\+', l)) + 1
            shutil.copy(os.path.join(fr, f'{k:03d}.png'), os.path.join(d, name + '-face.png'))
        if video:
            lst = os.path.join(fr, 'list.txt')
            with open(lst, 'w') as f:
                for k in range(len(lines)):
                    f.write(f"file '{k + 1:03d}.png'\nduration {pace(lines, k):.2f}\n")
                f.write(f"file '{len(lines):03d}.png'\n")
            subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'concat', '-safe', '0', '-i', lst,
                            '-vf', 'fps=30,format=yuv420p', '-c:v', 'libx264', '-crf', '18',
                            os.path.join(d, name + '.mp4')], check=True)
        print(f'terminal {name}: {len(lines)} lines')


# ---------------------------------------------------------------- audio
def buzzer(state, seconds):
    """Sample warnd's buzzer pin exactly as gpio_tick() drives it (src/warn/out_gpio.c).
    The tone is a stand-in for an active 3.3 V buzzer module (~2.7 kHz); the on/off timing is warnd's."""
    rate, f0 = 44100, 2700.0
    pin = {
        'drowsy': lambda dt: (dt % 30.0) < 0.15 or 0.30 <= (dt % 30.0) < 0.45,
        'distracted': lambda dt: (dt % 1.0) < 0.2,
        'unavailable': lambda dt: dt < 0.3,
    }[state]
    s, env = [], 0.0
    for i in range(int(rate * seconds)):
        dt = i / rate
        env += ((1.0 if pin(dt) else 0.0) - env) * 0.02        # 1 ms soft edges, no clicks
        x = math.sin(2 * math.pi * f0 * dt) + 0.3 * math.sin(2 * math.pi * 3 * f0 * dt)
        s.append(int(9000 * env * x))
    return rate, s


def audio():
    d = os.path.join(FILM, 'audio')
    os.makedirs(d, exist_ok=True)
    for st, sec in (('drowsy', 1.5), ('distracted', 3.0), ('unavailable', 1.0)):
        rate, s = buzzer(st, sec)
        with wave.open(os.path.join(d, f'buzzer-{st}.wav'), 'wb') as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
            w.writeframes(struct.pack(f'<{len(s)}h', *s))
    print('audio: 3 buzzer patterns')


UI_SHOTS = {  # docs/screenshots: the cluster states shared/UI-STYLE.md asks for
    'S2-calm.png': 'cluster-ok.png', 'S3-drowsy.png': 'cluster-drowsy.png',
    'S3b-distracted.png': 'cluster-distracted-eyes-on-road.png', 'S9-unavailable.png': 'cluster-unavailable.png',
    'S4b-ivi-dead.png': 'cluster-infotainment-stopped.png', 'S5-drowsy-ivi-dead.png': 'cluster-drowsy-infotainment-stopped.png',
    'S8a-naive-end.png': 'cluster-ring-no-policy.png', 'S8b-secure-end.png': 'cluster-ring-policy.png'}


def ui_only(d):
    """Cluster stills only, no film assets: python3 film/make-assets.py --ui docs/screenshots"""
    os.makedirs(d, exist_ok=True)
    srv = serve()
    try:
        for f, v, t, want, why in shots():
            if f in UI_SHOTS:
                shot(f'http://127.0.0.1:{PORT}/host/cluster.html?replay=/results/{v}-events.jsonl&seek={t:.3f}&stop={t:.3f}&still=1',
                     os.path.join(d, UI_SHOTS[f]))
                print('ui', UI_SHOTS[f], v, want or 'end')
    finally:
        srv.shutdown()


def main():
    if '--ui' in sys.argv:
        return ui_only(os.path.join(ROOT, sys.argv[sys.argv.index('--ui') + 1]))
    video = '--no-video' not in sys.argv
    if not os.path.exists(CHROME):
        sys.exit('set CHROME to a Chrome/Chromium binary')
    srv = serve()
    try:
        d = os.path.join(FILM, 'cluster')
        os.makedirs(d, exist_ok=True)
        with open(os.path.join(d, 'SHOTS.txt'), 'w') as idx:
            for f, v, t, want, why in shots():
                url = (f'http://127.0.0.1:{PORT}/host/cluster.html?replay=/results/{v}-events.jsonl'
                       f'&seek={t:.3f}&stop={t:.3f}&still=1')
                shot(url, os.path.join(d, f))
                idx.write(f'{f:24} {v:6} seek={t:7.3f}  {want or "end":11} {why}\n')
                print('cluster', f)
        terminal(video)
        audio()
    finally:
        srv.shutdown()


if __name__ == '__main__':
    main()
