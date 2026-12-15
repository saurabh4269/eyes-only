# Film assets (QEMU part)

> **This film was made from the run before the round-2 (`ADV`) tests.** That run's logs are kept
> in [`source-run/`](source-run/) so that every frame can still be checked. The current
> `results/` come from a later run with the round-2 tests added; the core counts are the same.
> Round 2 found two covert channels, not mentioned in the film (ARCHITECTURE.md §4).
> The film has not been re-rendered since.
> Exact correction text for the "four words" lines: [CORRECTION.md](CORRECTION.md).

**The film: [`closed-loop-qemu.mp4`](closed-loop-qemu.mp4)** (about 2 minutes, 1080p). Rebuild it with
`python3 film/make-film.py` after `make-assets.py`. Its narration script is
[`narration.txt`](narration.txt): an AI voice (gpt-4o-mini-tts). Each clip was transcribed back and
checked against the script, word for word. Every frame carries the badge *QNX 8.0 in QEMU x86_64 ·
simulated camera · recorded run*. The last card lists how the film was made.

Every shot from [docs/VIDEO.md](../docs/VIDEO.md) that can be made without a camera or the Pi,
built only from the recorded runs in `results/`. Rebuild after re-running the suite:

```sh
tests/run-all.sh            # re-records results/*-events.jsonl and *-console.log
python3 film/make-assets.py # about half a minute; headless Chrome + ffmpeg
```

The script finds each moment from markers in the logs (for example the first `state=DROWSY` after
`HARNESS: kill -9 infotainment`). It checks that the replayed cluster is really in the expected
state at that moment, and stops if it is not.

## What is here

| File | Shot / beat | What it is |
|---|---|---|
| `cluster/S2-calm.png` | S2, beats 1–2 | Cluster calm: green eye, DRIVER MONITOR ACTIVE, ring solid |
| `cluster/S3-drowsy.png` | S3, beat 3 | First DROWSY episode |
| `cluster/S3b-distracted.png` | spare | DISTRACTED (eyes away) |
| `cluster/S4a-ivi-alive.png` → `S4b-ivi-dead.png` | S4, beat 4 | Just before `kill -9` of infotainment, then the greyed tile and **INFOTAINMENT: DEAD** |
| `cluster/S5-drowsy-ivi-dead.png` | S5, beat 5 | DROWSY while infotainment is dead (*shown with infotainment stopped*) |
| `cluster/S9-unavailable.png` | S9, beat 9 | Lens covered: crossed camera, MONITOR UNAVAILABLE |
| `cluster/S8a-naive-end.png` / `S8b-secure-end.png` | S8, beats 8 and 10 | Ring broken (no policy) against ring solid (policy) |
| `cluster/SHOTS.txt` | | Which run and which replay position each still came from |
| `terminal/s6-naive-face.{txt,mp4}`, `-face.png`, `-final.png` | S6, beat 7 | The no-policy run: `peek` as infotainment root, `cam_open LEAKED`, the driver's face drawn line by line |
| `terminal/s7-secure-denied.{txt,mp4}`, `-final.png` | S7, beat 8 | The same command under the policy: every attack DENIED, `leaked=0 tampered=0` |
| `terminal.html` | S6, S7 | The same replay as a page, for live screen recording at any size: `terminal.html?src=terminal/s6-naive-face.txt` (serve the repo root over http) |
| `audio/buzzer-{drowsy,distracted,unavailable}.wav` | beats 3, 5, 9 | warnd's buzzer patterns, sampled from the same on/off rules as `gpio_tick()` in `src/warn/out_gpio.c` |

Live alternative for the cluster shots: `python3 host/mirror.py --replay results/secure-events.jsonl`,
then screen-record the browser. Per-line terminal frames (`terminal/*-frames/`) are regenerated
and not committed.

## Edits made to real output (disclose)

- **Terminal excerpts** are cut from `results/{naive,secure}-console.log`. The cut runs from the
  harness's "attacks as infotainment root" line to `PEEK SUMMARY`. Every line is the log's own,
  with two exceptions:
  - **The first line** (`# … /proc/boot/peek -v … --phys-mb 480`) is the command the harness ran
    (`image/harness.sh`), rebuilt with that run's process ids. The console log does not echo
    commands.
  - **One timing figure is trimmed.** `ATTACK cam_control TAMPERED froze the camera feed for N s`
    becomes `… froze the camera feed`. Per docs/VIDEO.md, no timing numbers appear in the film.
- **Reading pace** is chosen for the viewer, not taken from the run.
  Face rows appear quickly, and the film holds on the
  finished face and on the summary line.
- **The cluster stills** are a replay of the recorded event stream in `host/cluster.html`: the
  same page and the same events the live mirror showed. The mock camera stands in for Camera
  Module 3.
- **The buzzer sounds** are re-created. The on/off timing is warnd's own rule. The tone
  (2.7 kHz) stands in for an active 3.3 V buzzer module; its real pitch depends on the part.

## Not in this film (needs a person or the Pi)

- S1: driver's eyes in dashboard light (staged, parked car, disclosed).
- The Pi columns of the shot list: HARDWARE-BRINGUP.md steps 1–7 first (blocked on the
  Sensor Framework download, which needs a person with a myQNX login).
- Music (the narration is an AI voice; see above).
