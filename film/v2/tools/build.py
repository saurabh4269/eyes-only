#!/usr/bin/env python3
"""Eyes Only film: one timeline -> remotion/public/eyes/edit.json (picture), mix.wav (sound),
eyes-only.srt (captions for YouTube) and timeline.md (the cue sheet for AUDIT.md).

Picture comes only from captured ui/v2 frames (tools/capture.sh) and the two film pages (pages/).
Sound: the one ElevenLabs take (voice/take-s11), music/SFX from el.py (audio/), warnd's buzzer
patterns (../audio/buzzer-*.wav). Everything is placed here; Remotion just plays mix.wav.

Run: tools/.venv/bin/python tools/build.py   (light: ffmpeg + numpy on ~2 min of audio)
"""
import json, os, re, subprocess, sys
import numpy as np

V2 = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PUB = os.path.join(V2, 'remotion/public')
SHOTS = 'eyes/shots'
TAKE = os.path.join(V2, 'voice/take-s11')
VOF = os.path.join(V2, 'voice/final')
AUD = os.path.join(V2, 'audio')
BUZ = os.path.join(V2, '../audio')
SR = 48000
TEMPO = float(os.environ.get('TEMPO', '1.06'))   # voice: atempo (pitch kept), applied to every line

# ---------------------------------------------------------------- audio helpers
def load(path, af=None, ch=2):
    cmd = ['ffmpeg', '-v', 'error', '-i', path]
    if af: cmd += ['-af', af]
    cmd += ['-ac', str(ch), '-ar', str(SR), '-f', 'f32le', '-']
    a = np.frombuffer(subprocess.run(cmd, capture_output=True, check=True).stdout, dtype=np.float32)
    return a.reshape(-1, ch).copy()

def db(x): return 10 ** (x / 20)

RADIO = 'highpass=f=320,lowpass=f=3300,acompressor=threshold=-20dB:ratio=3:attack=5:release=80,asoftclip=type=tanh,volume=-1dB'

# ---------------------------------------------------------------- voice: tempo + timings
os.makedirs(VOF, exist_ok=True)
lines = json.load(open(os.path.join(TAKE, 'lines.json')))
words = json.load(open(os.path.join(TAKE, 'words.json')))
VO = {}
# v09 is re-voiced (same voice, model, settings and seed, in a short take after v08 for continuity):
# "Seven times, it got your face" overstated the log, because only 6 of the 7 LEAKED results read a frame
# (setuid_vision opened visiond's memory). The new line is "Seven tries. Seven times, it got in."
# and takes its clip and word times from voice/take-v09b instead of take-s11. It needs no head trim.
RETAKE = {'v09': os.path.join(V2, 'voice/take-v09b')}
TRIM = {}
SRCDIR = {}
for vid, d in RETAKE.items():
    rl = {l['id']: l for l in json.load(open(os.path.join(d, 'lines.json')))['lines']}[vid]
    lines['lines'] = [dict(rl, take=0) if l['id'] == vid else l for l in lines['lines']]
    words[vid] = json.load(open(os.path.join(d, 'words.json')))[vid]
    SRCDIR[vid] = d
# cuts (seconds of the original clip): v14 "Twenty tries." is dropped. The log has 20 refusals, but
# infotainment also made an allowed positive-control read and a shared-memory scan that found nothing,
# so "twenty tries" would overstate it. The line keeps "Twenty times, no." (results/SUMMARY.md: refused 20).
CUT = {'v14': (5.42, 6.68)}
TEXT = {'v14': 'Operation not permitted. [laughs softly] Best three words in computing. Twenty times, no.'}
for l in lines['lines']:
    src, dst = os.path.join(SRCDIR.get(l['id'], TAKE), l['file']), os.path.join(VOF, l['file'])
    tr = TRIM.get(l['id'], 0.0)
    cut = CUT.get(l['id'])
    if not os.path.exists(dst) or os.path.getmtime(dst) < os.path.getmtime(src) or os.environ.get('RETEMPO'):
        if cut:   # drop [c0, c1) of the original clip (cut inside the pauses), then tempo
            c0, c1 = cut
            fc = (f'[0]atrim=end={c0},afade=t=out:st={c0 - 0.012}:d=0.012[a];[0]atrim=start={c1},asetpts=PTS-STARTPTS,afade=t=in:d=0.012[b];'
                  f'[a][b]concat=n=2:v=0:a=1,atempo={TEMPO}')
            subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', src, '-filter_complex', fc, '-ar', str(SR), dst], check=True)
        else:
            af = (f'atrim=start={tr},asetpts=PTS-STARTPTS,afade=t=in:d=0.02,' if tr else '') + f'atempo={TEMPO}'
            subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', src, '-af', af, '-ar', str(SR), dst], check=True)
    if cut:
        c0, c1 = cut
        words[l['id']] = [[t, s, e] if e <= c0 else [t, s - (c1 - c0), e - (c1 - c0)] for t, s, e in words[l['id']] if not (c0 <= s < c1)]
        l = dict(l, text=TEXT[l['id']])
    a = load(dst, ch=1)[:, 0]
    # speech onset / end from the signal (-45 dBFS, 10 ms windows)
    w = 480; e = np.sqrt(np.convolve(a * a, np.ones(w) / w, 'same')); on = np.where(e > db(-45))[0]
    VO[l['id']] = dict(audio=a, dur=len(a) / SR, on=on[0] / SR if len(on) else 0, end=on[-1] / SR if len(on) else len(a) / SR,
                       text=l['text'], words=[(t, (s - tr) / TEMPO, (e2 - tr) / TEMPO) for t, s, e2 in words[l['id']]])
meta = dict(lines); meta['lines'] = [dict(l, dur=round(VO[l['id']]['dur'], 3), text=VO[l['id']]['text']) for l in lines['lines']]
meta['post'] = f'atempo={TEMPO} on every clip (voice/final); head trims {TRIM}; cuts {CUT}'
json.dump(meta, open(os.path.join(VOF, 'lines.json'), 'w'), indent=1)

def wt(vid, word):  # time of a word inside the (tempo'd) clip
    for t, s, e in VO[vid]['words']:
        if t.strip('.,?!:…').lower().startswith(word.lower()): return max(s, 0)
    raise KeyError((vid, word))

# ---------------------------------------------------------------- the timeline
segs, chips, vo, sfx, cues = [], [], [], [], []
def man(d): return json.load(open(os.path.join(PUB, SHOTS, d, 'manifest.json')))
def seg(d, start, dur, frm=0.0, rate=1.0):
    m = man(d); segs.append(dict(dir=f'{SHOTS}/{d}', start=round(start, 3), dur=round(dur, 3), from_=frm, rate=rate,
                                 count=m['frames'], fps=m['fps'], ext=m.get('ext', 'jpg')))
def say(vid, speech_at, **k):
    """place clip so its speech onset lands at film time speech_at; returns (clip_at, speech_end)"""
    at = speech_at - VO[vid]['on']; vo.append(dict(id=vid, at=at, **k)); return at, at + VO[vid]['end']
def fx(name, at, gain=0.0, af=None, path=None):
    sfx.append(dict(path=path or os.path.join(AUD, name + '.wav'), at=at, gain=gain, af=af, name=name))
def cue(t, what): cues.append((t, what))

# ---- S01-S04 cold open (<= 10 s): radio on -> killed mid-word -> DROWSY anyway -> radio back
A = 'A-kill'
cut_in_v01b = 0.30 / TEMPO                       # "...everyone still driv-" (hard cut inside "driving")
T_K = VO['v01a']['dur'] + cut_in_v01b            # the kill frame (src 1.8 s = slm kills ivi)
vo.append(dict(id='v01a', at=0.0, radio=True)); vo.append(dict(id='v01b', at=VO['v01a']['dur'], radio=True, cut=cut_in_v01b))
seg(A, 0, T_K - 0.9, 0.9, 0)                     # Night Drive on screen while the host talks
seg(A, T_K - 0.9, 0.9 + 1.2, 0.9)                # src 0.9 -> 3.0: kill at src 1.8, shutter, Offline
t = T_K + 1.2
seg(A, t, 2.3, 4.56); T_DROWSY = t + 0.04        # DROWSY lights amber (src 4.60)
t += 2.3
seg(A, t, 10.0 - t, 8.72); T_BACK = t + 0.08     # src 8.80: "Music's back."
cue(0, 'S01 radio on: "Music on. Monitor on." (A-kill src 0.9 held)'); cue(T_K, 'S02 ivi killed mid-word (A src 1.8)')
cue(T_DROWSY, 'S03 DROWSY with infotainment dead: "Music died. Warning didn\'t." (A src 4.6)'); cue(T_BACK, 'S04 slm restarts ivi: "Music\'s back." (A src 8.8)')
v02_at = T_BACK + 0.05 - VO['v02']['on']
vo.append(dict(id='v02', at=v02_at, radio_until=wt('v02', 'Lost') - 0.15))
fx('tapestop', T_K - 0.02, -4)
fx('buzzer-drowsy', T_DROWSY + 0.05, -9, 'highpass=f=500', os.path.join(BUZ, 'buzzer-drowsy.wav'))
fx('buzzer-drowsy', T_DROWSY + 1.55, -11, 'highpass=f=500', os.path.join(BUZ, 'buzzer-drowsy.wav'))
COLD = 10.0
assert vo[-1]['at'] + VO['v02']['end'] <= COLD + 0.05, ('cold open over 10 s', vo[-1]['at'] + VO['v02']['end'])

# ---- S05-S08: one real replay (?play=tour, the run's own events): calm -> DROWSY -> OK -> EYES ON ROAD
# -> OK -> "Music on. Monitor on.". Holds (rate 0) are added so each state change lands on its word;
# the event order is the recording's. Source times of the changes in T-tour (2.5 s holds in cluster.js):
TT = 'T-tour'; TT_DROWSY, TT_OK1, TT_DIST, TT_OK2, TT_BEFORE, TT_MAX = 1.8, 4.3, 6.8, 9.3, 11.8, 12.45
def drive(d, t0, t1, s0, events, smax):
    """film t0..t1 from source s0; each (film_at, src_at) event lands exactly (hold, then play into it)."""
    cf, cs = t0, s0
    for fa, sa in events:
        gf, gs = fa - cf, sa - cs
        assert gf >= gs - 1e-6, (d, fa, sa, gf, gs)
        if gf - gs > 1 / 30: seg(d, cf, gf - gs, cs, 0)
        if gs > 0: seg(d, fa - gs, gs, cs, 1)
        cf, cs = fa, sa
    play = max(0.0, min(t1 - cf, smax - cs))
    if play > 0: seg(d, cf, play, cs, 1)
    if t1 - cf - play > 1 / 30: seg(d, cf + play, t1 - cf - play, cs + play, 0)

# S05 the moment: eyes close -> DROWSY lands on "slow-blink"
t = COLD; cue(t, 'S05 tour replay: calm, then DROWSY on "slow-blink"')
at, e = say('v03', t + 0.3)
slow = at + wt('v03', 'slow')
t1 = e + 0.3
drive(TT, t, t1, 1.0, [(slow - 0.05, TT_DROWSY)], TT_OK1 - 0.15)
fx('buzzer-drowsy', slow + 0.05, -16, 'highpass=f=500', os.path.join(BUZ, 'buzzer-drowsy.wav'))
cue(slow - 0.05, 'S05 DROWSY (tour src 1.8)')

# S06 the law: back to OK on the cut, then EYES ON ROAD lands on "looking away" (ADDW = distraction warning)
t = t1; cue(t, 'S06 tour replay: OK, then EYES ON ROAD on "looking away"; ADDW chip')
at, e = say('v04', t + 0.35)
look = at + wt('v04', 'looking')
t1 = e + 0.3
seg(TT, t, 1.0, TT_OK1 - 0.05)                    # back to OK on the cut (the UI's own flash), then settle
drive(TT, t + 1.0, t1, TT_OK1 + 0.95, [(look - 0.05, TT_DIST)], TT_OK2 - 0.15)
chips.append(dict(kind='rail', start=t + 0.6, dur=look - 0.35 - (t + 0.6), label='EU 2019/2144 · ADDW', line='Every new car from 7\u00a0July\u00a02026'))
cue(look - 0.05, 'S06 EYES ON ROAD (tour src 6.8)')

# S07 why today fails: eyes back on the road -> "Watching. Not recording." under the Reuters line
t = t1; cue(t, 'S07 tour replay: back to OK, "Watching. Not recording."; Reuters chip')
at, e = say('v05', t + 0.3)
t1 = e + 0.3
drive(TT, t, t1, TT_OK2 - 0.05, [], TT_BEFORE - 0.15)
chips.append(dict(kind='rail', start=at + wt('v05', 'Reuters') - 0.1, dur=e - (at + wt('v05', 'Reuters')) - 0.1, label='Source', line='Reuters · 6 Apr 2023'))

# S08 setup: "Music on. Monitor on. Two separate programs." lands on "shares a computer"
t = t1; cue(t, 'S08 tour replay: "Music on. Monitor on." on "shares a computer"')
at, e = say('v06', t + 0.2)
T_SETUP_END = e
t1 = e + 0.25
drive(TT, t, t1, TT_BEFORE - 0.6, [(at + wt('v06', 'shares'), TT_BEFORE)], TT_MAX)
t = t1

# ---- S09-S10 the question and the twist (no policy run)
B = 'B-naive'
T_Q = t; cue(t, 'S09 naive run, policy off, src 1.0 held')
at, e = say('v07', t + 0.25)
X = at + wt('v07', 'gets') - 0.1 - 0.8            # audit pane opens (src 1.8) on "gets root"
seg(B, t, X - t, 1.0, 0)
chips.append(dict(kind='rail', start=t + 0.5, dur=X + 0.8 - 0.25 - (t + 0.5), label='Same car · same programs', line='Security policy off', color='#ff887a'))
TILE = [2.97, 3.63, 4.33, 6.03, 6.37, 6.70, 8.40]  # tile flips in the capture (tools/events.py)
tiles_b = [X + s - 1.0 for s in TILE]
for i, tt in enumerate(tiles_b): fx('leaktick', tt, -6 + i * 0.6)
fx('subdrop', tiles_b[-1] - 0.05, -4)
cue(X + 0.8, 'S10 audit pane: 7 attacks from infotainment root'); cue(tiles_b[-1], 'S10 counter reaches 7 (Frames leaked)')
cue(X + 9.43 - 1.0, 'S10 MONITOR UNAVAILABLE: "No policy. Root also killed the detector."')
_, e = say('v08', max(e + 0.35, tiles_b[1] + 0.1))
assert e < tiles_b[-1] + 0.3, 'v08 runs into the counter'
_, e = say('v09', tiles_b[-1] + 0.35)
T_FACE = e + 0.2
seg(B, X, T_FACE - X, 1.0)
T_DRONE_END = X + 9.43 - 1.0

# ---- S11 the face (root's terminal, no policy)
t = T_FACE; cue(t, 'S11 root shell, no policy: the 160x120 frame drawn as ASCII')
seg('S-naive', t, 99, 0)
fx('powerdown', t + 0.18, -8)
for k in range(6): fx('keyclick', t + 0.95 + 0.2 * k, -16)
face_done = t + 0.95 + 6 * 0.2 + 0.45 + 17 * 0.085
_, e = say('v10', face_done + 0.4, whisper=True)
_, e = say('v11', e + 0.55)
T_HUM = (t + 0.5, e + 0.4)
t = e + 0.45; segs[-1]['dur'] = round(t - segs[-1]['start'], 3)

# ---- S12 the flip (policy on)
C = 'C-secure'; T_FLIP = t; cue(t, 'S12 policy-on run: same attacks')
seg(C, t, 7.9, 1.0)                              # src 1.0 -> 8.9
tiles_c = [t + s - 1.0 for s in TILE]
for tt in tiles_c: fx('blocktick', tt, -9)
seg(C, t + 7.9, 99, 10.3)                         # drop src 8.9-10.3 (no visible change)
T_ZERO = t + 7.9 + 0.13; cue(T_ZERO, 'S12 "Root got zero frames." counter 0 (src 10.43; 1.4 s with no change dropped)')
say('v12', t + 0.2)
_, e = say('v13', T_ZERO + 0.35)
t = e + 0.4; segs[-1]['dur'] = round(t - segs[-1]['start'], 3)

# ---- S13 proof (root's terminal, policy on)
cue(t, 'S13 root shell, policy on: 20 DENIED lines')
seg('S-secure', t, 99, 0)
fx('powerdown', t + 0.18, -10)
for k in range(0, 33, 2): fx('keyclick', t + 0.95 + 0.14 * k, -22)
_, e = say('v14', t + 0.55)
t = e + 0.3; segs[-1]['dur'] = round(t - segs[-1]['start'], 3)

# ---- S14 insight: four words (cut on each word)
cue(t, 'S14 four words: calm/drowsy/distracted/unavailable + /dev/dms/status chips')
at, e15 = say('v15', t + 0.25)
w = [at + wt('v15', x) for x in ('Okay', 'Drowsy', 'Distracted', 'Unavailable')]
seg('D-calm', t, w[1] - 0.06 - t)
seg('D-drowsy', w[1] - 0.06, w[2] - w[1])
seg('D-distracted', w[2] - 0.06, w[3] - w[2])
T_UNAV = w[3] - 0.06
ACC = {'OK': '224,229,238', 'DROWSY': '255,175,52', 'DISTRACTED': '255,74,58', 'UNAVAILABLE': '255,175,52'}
ends = [w[1] - 0.06, w[2] - 0.06, w[3] - 0.06, e15 + 0.45]
for i, (word, st) in enumerate(zip(ACC, [w[0] - 0.06] + ends[:3])):
    chips.append(dict(kind='status', start=st, dur=ends[i] - st + (0.25 if i == 3 else 0.0), label='/dev/dms/status', word=word, accent=ACC[word]))
    fx('chime', w[i], -14, f'asetrate={SR}*{2 ** ([0, 2, 4, 7][i] / 12):.4f},aresample={SR}')
t = e15 + 0.2

# ---- S15 never silent
cue(T_UNAV, 'S15 unavailable still: "Lens covered? We say so."')
at, e = say('v16', t + 0.3)
T_COMB = at + wt('v16', 'Even') - 0.08
seg('D-unavailable', T_UNAV, T_COMB - T_UNAV)
cue(T_COMB, 'S15 combined still: "Both down. Still warning."')
fx('buzzer-unavailable', T_COMB + 0.1, -12, 'highpass=f=500', os.path.join(BUZ, 'buzzer-unavailable.wav'))
fx('buzzer-unavailable', T_COMB + 1.1, -14, 'highpass=f=500', os.path.join(BUZ, 'buzzer-unavailable.wav'))
t = e + 0.3
seg('D-combined', T_COMB, t - T_COMB)

# ---- S16 payoff
cue(t, 'S16 drowsy still: "Take a break."')
at, e = say('v17', t + 0.3)
fx('turnsignal', at + wt('v17', 'Pull') - 0.05, -10)
T_END = e + 0.35
seg('D-drowsy', t, T_END - t)

# ---- S17 end card
cue(T_END, 'S17 end card: EYES ONLY, "Can warn. Can\'t spy.", repo URL')
seg('E-card', T_END, 99, 0)
at, e = say('v18', T_END + 1.0, radio=True)
DUR = round(e + 1.6, 2)
segs[-1]['dur'] = round(DUR - T_END, 3)

# ---------------------------------------------------------------- write the picture edit
for s in segs: s['from'] = s.pop('from_')
edit = dict(fps=30, duration=DUR, audio='eyes/mix.wav', segments=segs, chips=[{k: (round(v, 3) if isinstance(v, float) else v) for k, v in c.items()} for c in chips])
json.dump(edit, open(os.path.join(PUB, 'eyes/edit.json'), 'w'), indent=1)

# ---------------------------------------------------------------- the mix
N = int((DUR + 0.5) * SR); mix_vo = np.zeros((N, 2), np.float32); mix_fx = np.zeros((N, 2), np.float32)
mix_mu = np.zeros((N, 2), np.float32); mix_amb = np.zeros((N, 2), np.float32)
def put(buf, a, at, gain=0.0, fin=0.004, fout=0.008):
    a = a.copy(); n = len(a)
    if a.ndim == 1: a = np.repeat(a[:, None], 2, 1)
    fi, fo = int(fin * SR), int(fout * SR)
    if fi: a[:fi] *= np.linspace(0, 1, fi)[:, None]
    if fo: a[-fo:] *= np.linspace(1, 0, fo)[:, None]
    i0 = int(round(at * SR)); j0 = max(0, -i0); i0 = max(0, i0); n = min(n - j0, N - i0)
    if n > 0: buf[i0:i0 + n] += a[j0:j0 + n] * db(gain)

speech = np.zeros(N, bool)
for c in vo:
    v = VO[c['id']]; a = v['audio']
    if c.get('cut'):
        a = a[:int(c['cut'] * SR)]
    if c.get('radio'):
        a = load(os.path.join(VOF, c['id'] + '.wav'), RADIO, 1)[:, 0][:len(a)]
    if c.get('radio_until'):                        # radio EQ for the first words, then he "steps out" of the radio
        r = load(os.path.join(VOF, c['id'] + '.wav'), RADIO, 1)[:, 0][:len(a)]
        k = int(c['radio_until'] * SR); x = int(0.25 * SR); m = np.ones(len(a)); m[:k] = 0
        m[k:k + x] = np.linspace(0, 1, min(x, len(a) - k)); a = r * (1 - m) + a * m
    g = -7.0 if c.get('whisper') else 0.0         # the whisper must sit under everything around it
    put(mix_vo, a, c['at'], g, fout=0.006 if c.get('cut') else 0.02)
    i0 = int((c['at'] + v['on']) * SR); i1 = int((c['at'] + min(v['end'], len(a) / SR)) * SR); speech[max(0, i0):i1] = True
for f in sfx:
    put(mix_fx, load(f['path'], f['af']), f['at'], f['gain'], fout=0.03)

# music and ambience as gain automation (dB keyframes)
def env(keys):
    tt = np.arange(N) / SR; ks = sorted(keys); return db(np.interp(tt, [k[0] for k in ks], [k[1] for k in ks])).astype(np.float32)[:, None]
nd = load(os.path.join(AUD, 'nightdrive.wav')); nd_r = load(os.path.join(AUD, 'nightdrive.wav'), RADIO + ',pan=stereo|c0=c0+c1|c1=c0+c1')
rs = load(os.path.join(AUD, 'resolve.wav')); rs_r = load(os.path.join(AUD, 'resolve.wav'), RADIO + ',pan=stereo|c0=c0+c1|c1=c0+c1')
dr = load(os.path.join(AUD, 'drone.wav')); hum = load(os.path.join(AUD, 'crthum.wav')); ty = load(os.path.join(AUD, 'tyres.wav'))
def lay(buf, a, at, keys, src_at=0.0):
    i0 = int(at * SR); s0 = int(src_at * SR); n = min(len(a) - s0, N - i0)
    seg_ = np.zeros((N, 2), np.float32); seg_[i0:i0 + n] = a[s0:s0 + n]; buf += seg_ * env(keys)
OFF = -60
# radio before the kill, cut dead at T_K (the tape-stop SFX carries the stop)
lay(mix_mu, nd_r, 0, [(0, -13), (T_K - 0.01, -13), (T_K, OFF)])
# radio back on restart, mid-phrase, then opens to full-range score
lay(mix_mu, nd_r, 0, [(0, OFF), (T_BACK, OFF), (T_BACK + 0.35, -13), (COLD - 0.6, -13), (COLD + 0.8, OFF)])
lay(mix_mu, nd, 0, [(0, OFF), (COLD - 1.2, OFF), (COLD + 0.6, -17), (T_SETUP_END - 2.5, -17), (T_Q + 2.0, -26), (T_Q + 4.5, OFF)])
lay(mix_mu, dr, T_Q - 0.5, [(0, OFF), (T_Q - 0.5, OFF), (T_Q + 2.0, -18), (T_DRONE_END - 0.05, -18), (T_DRONE_END + 0.1, OFF)])
lay(mix_mu, hum, T_HUM[0], [(0, OFF), (T_HUM[0], OFF), (T_HUM[0] + 0.5, -24), (T_HUM[1] - 0.5, -24), (T_HUM[1], OFF)])
# warm score returns on the flip and resolves; radio-EQ'd for the sign-off on the end card
lay(mix_mu, rs, T_FLIP - 0.3, [(0, OFF), (T_FLIP - 0.3, OFF), (T_FLIP + 1.0, -16), (T_END - 0.3, -16), (T_END + 0.5, OFF)])
lay(mix_mu, rs_r, T_FLIP - 0.3, [(0, OFF), (T_END - 0.3, OFF), (T_END + 0.5, -14), (DUR - 1.6, -16), (DUR, OFF)])
# tyre hiss under everything, up in the cold-open silence, gone with the face
lay(mix_amb, ty, 0, [(0, -30), (T_K, -30), (T_K + 0.1, -23), (T_BACK, -23), (T_BACK + 1, -31), (T_FACE, -31), (T_FACE + 0.4, OFF),
                     (T_FLIP, OFF), (T_FLIP + 1.0, -33), (DUR - 2, -33), (DUR, OFF)])
# duck music + ambience under speech: -9 dB, 0.12 s attack, 0.45 s release
d = speech.astype(np.float32); k1, k2 = int(0.12 * SR), int(0.45 * SR)
att = np.convolve(d, np.ones(k1) / k1, 'same'); rel = np.convolve(d, np.ones(k2) / k2, 'full')[:N]
duck = db(-9 * np.clip(np.maximum(att, rel), 0, 1)).astype(np.float32)[:, None]
mix = mix_vo + mix_fx + (mix_mu + mix_amb) * duck
out = os.path.join(V2, 'build'); os.makedirs(out, exist_ok=True)
def wav(a, p):
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-i', '-', '-c:a', 'pcm_s24le', p], input=a.astype(np.float32).tobytes(), check=True)
wav(mix, os.path.join(out, 'mix-raw.wav')); wav(mix_vo, os.path.join(out, 'stem-vo.wav'))
# loudness: -14 LUFS integrated, true peak <= -1.5 dBTP (two-pass loudnorm, linear)
m = subprocess.run(['ffmpeg', '-hide_banner', '-i', os.path.join(out, 'mix-raw.wav'), '-af', 'loudnorm=I=-14:TP=-1.5:LRA=11:print_format=json', '-f', 'null', '-'],
                   capture_output=True, text=True).stderr
j = json.loads(m[m.rindex('{'):m.rindex('}') + 1])
ln = f"loudnorm=I=-14:TP=-1.5:LRA=11:measured_I={j['input_i']}:measured_TP={j['input_tp']}:measured_LRA={j['input_lra']}:measured_thresh={j['input_thresh']}:offset={j['target_offset']}:linear=true"
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', os.path.join(out, 'mix-raw.wav'), '-af', ln + ',aresample=48000', '-c:a', 'pcm_s16le', '-t', str(DUR), os.path.join(PUB, 'eyes/mix.wav')], check=True)

# ---------------------------------------------------------------- captions (SRT) and cue sheet
def ts(x): h, r = divmod(x, 3600); mi, s = divmod(r, 60); return f'{int(h):02d}:{int(mi):02d}:{int(s):02d},{int(round((s % 1) * 1000)) % 1000:03d}'
srt, n = [], 0
for c in vo:
    if c['id'] == 'v01b': continue
    text = re.sub(r'\[[^\]]*\]', '', VO[c['id']]['text']).strip()
    if c['id'] == 'v01a': text = 'Evening, night owls. This one\'s for everyone still driv—'
    text = re.sub(r'\s+', ' ', text)
    st = c['at'] + VO[c['id']]['on']; en = c['at'] + VO[c['id']]['end'] + (cut_in_v01b if c['id'] == 'v01a' else 0)
    n += 1; srt.append(f'{n}\n{ts(st)} --> {ts(en)}\n{text}\n')
open(os.path.join(V2, 'eyes-only.srt'), 'w').write('\n'.join(srt))
with open(os.path.join(V2, 'build/timeline.md'), 'w') as fh:
    fh.write(f'# Eyes Only cue sheet (generated by tools/build.py, TEMPO={TEMPO})\n\nDuration {DUR:.2f} s\n\n| time | picture |\n|---|---|\n')
    for tt, wh in sorted(cues): fh.write(f'| {tt:6.2f} | {wh} |\n')
    fh.write('\n| time | voice | speech |\n|---|---|---|\n')
    for c in vo: fh.write(f"| {c['at'] + VO[c['id']]['on']:6.2f} | {c['id']} | {VO[c['id']]['text']} |\n")
    fh.write('\n| time | sfx |\n|---|---|\n')
    for f in sorted(sfx, key=lambda f: f['at']): fh.write(f"| {f['at']:6.2f} | {f['name']} ({f['gain']} dB) |\n")
print(f'duration {DUR:.2f} s · cold open ends {COLD} s (v02 speech ends {v02_at + VO["v02"]["end"]:.2f}) · {len(segs)} segments · {len(vo)} voice cues · {len(sfx)} sfx')
print('loudnorm input', j['input_i'], 'LUFS, TP', j['input_tp'])
