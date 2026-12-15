#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Assemble the QEMU demo film (film/closed-loop-qemu.mp4) from film assets.

Run film/make-assets.py first (stills, terminal replays, buzzer WAVs). Narration WAVs are in
film/voice/ (AI voice, script in film/narration.txt). Every picture is a real recorded run:
cluster stills replayed from results/secure-events.jsonl / naive-events.jsonl, terminal replays
cut from results/*-console.log. A badge on every frame says "QNX 8.0 in QEMU x86_64 · simulated
camera · recorded run". Light work: ~20 Chrome screenshots and a ~2 min 1080p encode.
"""
import os, re, shutil, subprocess, sys, tempfile, urllib.parse

FILM = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(FILM)
sys.path.insert(0, FILM)
import importlib.util
spec = importlib.util.spec_from_file_location('assets', os.path.join(FILM, 'make-assets.py'))
A = importlib.util.module_from_spec(spec); spec.loader.exec_module(A)

FPS = 30


def dur(path):
    return float(subprocess.check_output(['ffprobe', '-v', 'error', '-show_entries', 'format=duration',
                                          '-of', 'csv=p=0', path]).decode().strip())


def counts():
    """Pass/fail and attack counts from results/SUMMARY.md (licence-safe: counts, no timings)."""
    rows = {}
    for l in open(os.path.join(ROOT, 'results', 'SUMMARY.md')):
        m = re.match(r'\| (naive|secure|prod) \| (\d+)/(\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \| (\d+) \|', l)
        if m:
            rows[m.group(1)] = [int(x) for x in m.groups()[1:]]
    return rows


def segments():
    c = counts()
    n, s, p = c['naive'], c['secure'], c['prod']
    V = lambda k: os.path.join(FILM, 'voice', k + '.wav')
    B = lambda k: os.path.join(FILM, 'audio', f'buzzer-{k}.wav')
    T = 'terminal/s6-naive-face-frames/001.png'
    results = '|'.join([
        f'Same binaries, booted in QEMU three times. Functional tests: **{n[0]}/{n[1]}**, **{s[0]}/{s[1]}**, **{p[0]}/{p[1]}** pass.',
        f'Infotainment attacks, **no policy**: {{r}}{n[2]} leaked frames, {n[3]} tamperings{{/}}',
        f'Infotainment root, **QNX policy**: {{g}}{s[2]} leaked, {s[3]} tampered, {s[4]} refused{{/}}',
        f'Compromised detector trying to get frames out: {{r}}{n[5]} of {n[5]+n[6]} ways work{{/}} without the policy, {{g}}{s[5]} of {s[5]+s[6]}{{/}} with it',
        f'Production setting (infotainment not root): {{g}}{p[2]} leaked, {p[5]} exfiltrated{{/}}, shared-memory channel closed',
        '{d}Counts from results/SUMMARY.md, written by tests/run-all.sh from the run logs.{/}'])
    disclose = '|'.join([
        '{d}QNX 8.0 running in QEMU x86_64. A simulated camera (synthetic face) stands in for Camera Module 3.{/}',
        '{d}Infotainment is a small stand-in program with root powers, not a real head unit.{/}',
        '{d}The cluster is drawn on the host from warnd\'s output on the guest\'s cluster serial port.{/}',
        '{d}Cluster and terminal are replays of recorded runs, at viewing pace. One timing figure trimmed.{/}',
        '{d}Beeps re-created from warnd\'s buzzer pattern. Narration: AI-generated voice.{/}',
        '{d}Code, logs and how to reproduce: README.md · tests/run-all.sh{/}'])
    # (kind, source, card params, min seconds, [(audio, offset)])
    return [
        ('card', None, dict(mode='title', h='Closed Loop', sub='A driver-monitoring camera that can warn you, but can\'t spy on you.',
                            small='QNX 8.0 · QEMU x86_64 · simulated camera'), 4.0, []),
        ('card', None, dict(bg='cluster/S2-calm.png'), 0, [(V('n1'), 0.6)]),
        ('card', None, dict(bg='cluster/S2-calm.png', cap='EU Regulation 2019/2144 · driver distraction warning · all new registrations from 7 July 2026'), 0, [(V('n2'), 0.3)]),
        ('card', None, dict(bg='cluster/S3-drowsy.png', cap='simulated camera: eyes closed'), 3.6, [(B('drowsy'), 0.4)]),
        ('card', None, dict(bg='cluster/S4a-ivi-alive.png', cap='infotainment: music, apps, connection'), 0, [(V('n3'), 0.3)]),
        ('card', None, dict(bg='cluster/S4b-ivi-dead.png', cap='kill -9 infotainment'), 2.6, []),
        ('card', None, dict(bg='cluster/S5-drowsy-ivi-dead.png', cap='eyes closed again, infotainment still dead'), 3.6, [(V('n4'), 0.2), (B('drowsy'), 0.5)]),
        ('card', None, dict(bg=T, cap='the same code, with no security policy', tag='no security policy · infotainment root', tagc='red'), 0, [(V('n5'), 0.4)]),
        ('video', 'terminal/s6-naive-face.mp4', dict(tag='no security policy · infotainment root', tagc='red'), 0, []),
        ('video', 'terminal/s7-secure-denied.mp4', dict(tag='QNX security policy · infotainment root', tagc='green'), 0, [(V('n6'), 0.6)]),
        ('card', None, dict(bg='cluster/S8a-naive-end.png', cap='no policy: camera data NOT confined', tag='no security policy', tagc='red'), 2.6, []),
        ('card', None, dict(bg='cluster/S8b-secure-end.png', cap='QNX policy: camera data stays in car', tag='QNX security policy', tagc='green'), 3.0, []),
        ('card', None, dict(bg='cluster/S9-unavailable.png', cap='lens covered'), 0, [(V('n7'), 0.6), (B('unavailable'), 0.2)]),
        ('card', None, dict(mode='text', h='What the recorded runs show', lines=results), 8.0, []),
        ('card', None, dict(bg='cluster/S8b-secure-end.png'), 0, [(V('n8'), 0.5)]),
        ('card', None, dict(mode='title', h='Closed Loop', sub='It warns you. Four words are all that leave the camera.',
                            small='QNX 8.0 · secpol · slm'), 3.5, []),
        ('card', None, dict(mode='text', h='How this was made', lines=disclose), 5.0, []),
    ]


def main():
    out = os.path.join(FILM, 'closed-loop-qemu.mp4')
    tmp = tempfile.mkdtemp(prefix='cl-film-')
    srv = A.serve()
    try:
        clips, audio, t = [], [], 0.0
        for i, (kind, src, params, mind, sounds) in enumerate(segments()):
            need = max([mind] + [off + dur(a) + 0.7 for a, off in sounds if '/voice/' in a] + [0])
            png = os.path.join(tmp, f'{i:02d}.png')
            clip = os.path.join(tmp, f'{i:02d}.mp4')
            if kind == 'card':
                A.shot(f'http://127.0.0.1:{A.PORT}/film/card.html?' + urllib.parse.urlencode(params), png, budget=2000)
                d = max(need, 2.0)
                cmd = ['-loop', '1', '-framerate', str(FPS), '-t', f'{d:.2f}', '-i', png,
                       '-vf', f'fade=in:st=0:d=0.25,fade=out:st={d - 0.25:.2f}:d=0.25,format=yuv420p']
            else:
                badge = dict(params, mode='badge')
                A.shot(f'http://127.0.0.1:{A.PORT}/film/card.html?' + urllib.parse.urlencode(badge), png, budget=1500, transparent=True)
                d = max(need, dur(os.path.join(FILM, src)))
                cmd = ['-i', os.path.join(FILM, src), '-i', png, '-filter_complex',
                       f'[0:v]tpad=stop_mode=clone:stop_duration=30[v];[v][1:v]overlay=0:0,trim=duration={d:.2f},'
                       f'fade=in:st=0:d=0.25,fade=out:st={d - 0.25:.2f}:d=0.25,format=yuv420p']
            subprocess.run(['ffmpeg', '-y', '-loglevel', 'error'] + cmd + ['-r', str(FPS), '-c:v', 'libx264', '-preset', 'veryfast',
                            '-crf', '20', '-an', clip], check=True)
            clips.append(clip)
            audio += [(a, t + off) for a, off in sounds]
            print(f'{i:2d} {kind:5} {d:5.1f}s  {params.get("bg") or src or params.get("h")}')
            t += d
        lst = os.path.join(tmp, 'list.txt')
        with open(lst, 'w') as f:
            f.writelines(f"file '{c}'\n" for c in clips)
        video = os.path.join(tmp, 'video.mp4')
        subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'concat', '-safe', '0', '-i', lst, '-c', 'copy', video], check=True)
        ins, fl = ['-i', video], []
        for k, (a, at) in enumerate(audio):
            ins += ['-i', a]
            vol = 0.35 if '/audio/' in a else 1.0
            fl.append(f'[{k + 1}:a]aresample=48000,aformat=channel_layouts=stereo,volume={vol},adelay={int(at * 1000)}:all=1[a{k}]')
        fl.append(''.join(f'[a{k}]' for k in range(len(audio))) + f'amix=inputs={len(audio)}:normalize=0:duration=longest,apad[aout]')
        subprocess.run(['ffmpeg', '-y', '-loglevel', 'error'] + ins + ['-filter_complex', ';'.join(fl), '-map', '0:v', '-map', '[aout]',
                        '-c:v', 'copy', '-c:a', 'aac', '-b:a', '160k', '-shortest', out], check=True)
        print(f'wrote {out}: {dur(out):.1f} s')
    finally:
        srv.shutdown()
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == '__main__':
    main()
