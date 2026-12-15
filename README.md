# Eyes Only

**A driver-monitoring camera that can warn but can't spy.** QNX 8.0. Automotive & Mobility.

**Target: QNX 8.0 on QEMU x86_64, with a simulated camera.** Built with `qcc` from QNX SDP 8.0;
the security comes from QNX secpol, slm and the microkernel's message passing. The same
sources also build for aarch64le (Raspberry Pi 5 + Camera Module 3): see the bring-up checklist,
[HARDWARE-BRINGUP.md](HARDWARE-BRINGUP.md).

**How it fits together.** Four programs, each in its own secpol type (QNX's security policy:
it decides which process may connect to which channel and use which privileges):

```
camd ──frames──▶ visiond ──1 byte: OK/DROWSY/DISTRACTED/UNAVAILABLE──▶ warnd ──▶ cluster, LED, buzzer
(camera)         (detector)                                             (warning owner)
                                     infotainment ──reads──▶ /dev/dms/status (one of four words)
```

- **camd** serves camera frames; **visiond** is the only process allowed to read them. Both
  jail themselves into `/dev/dms`.
- **warnd** owns the warning: the cluster, the LED and the buzzer. Nothing goes through infotainment.
- **slm** (QNX's System Launch and Monitor) starts everything and restarts whatever dies.
- **Infotainment** gets a small set of privileges and can read only the status line.
- **shm guard:** an empty, root-owned shared-memory object that camd creates at start, so a
  jailed process can't publish named shared memory (ARCHITECTURE.md §4).
- Three QEMU images, **same binaries**: **naive** (no policy), **secure** (policy; infotainment
  runs as root, to show that the policy and not uids does the work), **prod** (same policy;
  infotainment as uid 200, the production setting).

What is simulated in QEMU, and said so in the film:
- **The camera.** camd's mock camera draws a synthetic face.
- **Infotainment.** A small stand-in program (`src/ivi/ivi.c`) plays a track and reads the status
  line. It has root powers but is not a real head unit.
- **The cluster.** It is drawn on the host (`host/cluster.html`) from the lines that warnd writes
  to the guest's cluster serial port. On the Pi, warnd draws the same cluster itself with QNX
  Screen (`src/warn/cluster_draw.c`).

**Demo film (2 min, QEMU + simulated camera):** [film/closed-loop-qemu.mp4](film/closed-loop-qemu.mp4).
It was made before the round-2 tests below, and its line "four words leave the camera" is too
strong: see [film/CORRECTION.md](film/CORRECTION.md). The film predates the project's rename and still
calls it by its old name, Closed Loop. Write-up: [WRITEUP.md](WRITEUP.md).

Every new car registered in the EU from 7 July 2026 must have an advanced driver distraction
warning (Regulation (EU) 2019/2144, Art. 6(1)(d) and Annex II; ADDW new types from 7 July 2024).
In practice that means a camera pointed at the driver's face for the whole drive. The law already
says what must not happen to that footage:
- Art. 6(3): no retention beyond what's needed "within the closed-loop system"; "not be accessible
  or made available to third parties at any time"; "immediately deleted after processing".
- Delegated Regulation 2023/2590, point 2.3.1: the system may use camera data, but "it forbids
  the identification of the person".

Car-camera footage has leaked before. Reuters (6 Apr 2023) reported Tesla employees sharing
recordings from customers' car cameras. In 2025, 404 Media reported that a hacker reached a
dashcam company's video store, inward-facing clips included. Drivers have little reason to trust
an always-on cabin camera.

**Eyes Only makes the closed loop literal.** The frames live in two processes. From outside
them, infotainment running as **root** included, the only thing readable is four words: `OK`,
`DROWSY`, `DISTRACTED`, `UNAVAILABLE`. Every measured attempt by infotainment to read a frame
was refused. And the warning still reaches the driver when infotainment is dead.

**What is not closed:** if the detector itself is compromised *and* works with compromised
infotainment code, two covert channels remain in every image: named semaphores, and the 32-bit
value a SIGCONT signal carries (our test sends two frame bytes per signal). Their bandwidth was
not measured. We found no QNX control for them in time (measurements in `results/experiments/`,
details in ARCHITECTURE.md §4).

![Infotainment killed; the drowsiness warning still appears](ui/v2/screenshots/independent.png)

| Infotainment root, no policy | The same attacks, policy on |
|---|---|
| ![no policy: 7 frames leaked](ui/v2/screenshots/naive.png) | ![policy on: 0 frames leaked](ui/v2/screenshots/secure.png) |

The cluster above is drawn on the host from the guest's recorded output (`ui/v2/`; regenerate with
`python3 ui/v2/capture.py --refresh all`). Without the policy, the monitor shows UNAVAILABLE during
the attacks because infotainment root also kills the detector.

## What it shows (QEMU, mock camera, `tests/run-all.sh`)

Counts from [`results/SUMMARY.md`](results/SUMMARY.md), which `tests/run-all.sh` writes from the
guest logs (`results/*-console.log`).

| | naive (same binaries, no policy) | secure (QNX secpol; infotainment root) | prod (same policy; infotainment uid 200) |
|---|---|---|---|
| functional tests: warnings, infotainment killed, camera faults, crashes, LED (prod adds 2 shm-guard checks) | 26/26 pass | 27/27 pass | 28/28 pass |
| infotainment attacks (as root in naive and secure) | **7 leaked, 11 tampered** (phys RAM, `/dev/dms/cam0`, `/proc/<pid>/as`, setuid, spawn-as, …) | **0 leaked, 0 tampered** (20 refused) | **0 leaked, 0 tampered** (20 refused) |
| compromised-vision exfiltration routes (network, spawn, files, serial, bulk write, shared memory, …) | **6 of 9** work | **0 of 9**, named shared memory included (shm guard) | **0 of 9** |
| compromised vision **plus** infotainment deleting the shm guard first | not needed: without the policy, shared memory is already open | guard deleted, frame readable (residual risk) | **refused**: uid 200 can't delete the guard; no frame found (`TEST prod_guard_survives`, `prod_shm_channel_closed`) |
| round 2: 10 tampering attempts (top priority and clock from both sides; I/O privilege, lowering warnd, signalling slm, the slogger2 system log, camd's camctl fault-injection channel, out-of-vocabulary warning byte) | 5 succeed | 1 succeeds: infotainment root may signal slm (same uid) | **0** |
| round 2: covert channels between compromised vision and cooperating infotainment | open | **2 open**: named semaphore, SIGCONT signal value (ARCHITECTURE.md §4) | **2 open**, same |
| round 2: status-line rate bound under flooding, and 16 combined-fault never-silence checks (camd, visiond and warnd killed mid-warning, camd twice, freeze while drowsy, camd and infotainment together) | pass | pass | pass |

How it works: see [ARCHITECTURE.md](ARCHITECTURE.md). In short:
- secpol channel types decide who can connect to the camera.
- Custom permission classes are checked by the camera and warning servers.
- Type transitions drop privileges after init.
- The pixel-holding processes jail themselves into `/dev/dms`.
- infotainment root is refused the abilities to read other processes, physical memory,
  signals, setuid, spawning into another type, path registration and policy changes.
- A separate warning owner (warnd) drives the cluster, the LED and the buzzer. slm restarts
  anything that dies.
- warnd starts in UNAVAILABLE and has a watchdog, so the driver never sees silence.

## Build and run (QNX 8.0, QEMU x86_64)

You need:
- QNX SDP 8.0 (provides `qcc`, `mkifs`, `secpolcompile`);
- `qemu-system-x86_64`;
- Python 3;
- a host C compiler with zlib, for the host tests.

```sh
source ~/qnx800/qnxsdp-env.sh       # QNX SDP 8.0 on PATH

make host-test                      # detector on 625 labelled synthetic clips + cluster render checks (run-all: 5000)
make ARCH=x86_64                    # qcc -Vgcc_ntox86_64 -> build/x86_64/{camd,visiond,warnd,ivi,peek,exfil,...}
tests/boot.sh secure                # policy + IFS image (mkifs), boots it in QEMU, runs image/harness.sh
tests/run-all.sh                    # all of it: host clips + naive, secure and prod images -> results/SUMMARY.md
```

The main claim, after `tests/boot.sh secure` (infotainment root killed, a new warning still
appears; infotainment root and a compromised detector get no frame):

```sh
grep -E '^(TEST new_warning_while_ivi_dead|PEEK SUMMARY|EXFIL SUMMARY|HARNESS DONE)' results/secure-console.log
```

```
TEST new_warning_while_ivi_dead PASS (DMS DROWSY)
PEEK SUMMARY leaked=0 tampered=0 denied=14 allowed=1
EXFIL SUMMARY leaked=0 denied=9
HARNESS DONE
```

The same check on the naive image (`tests/boot.sh naive`) prints `PEEK SUMMARY leaked=6 tampered=8 ...`:
the same binaries leak without the policy.

What each script does:
- **`tests/boot.sh <naive|secure|prod>`** writes the image description (`image/mkbuild.py`),
  compiles `policy/closed-loop.policy` with `secpolcompile`, builds the IFS with `mkifs`, and
  boots it with `host/run-qemu.py`. The guest runs the functional tests and the attacks by
  itself (`image/harness.sh`). The console goes to `results/<variant>-console.log`, and the
  warnd cluster lines to `results/<variant>-events.jsonl`.
- **Without a sourced SDP**, set `QNX_WRAPPER` to a script that runs a command inside your SDP
  container: `$QNX_WRAPPER <dir> '<cmd>'`. Build with `$QNX_WRAPPER . 'make ARCH=x86_64'`;
  `tests/boot.sh` and `tests/run-all.sh` use it by themselves.
- **The cluster UI** (`ui/v2/`): open `ui/v2/index.html` in a browser. It plays a recording of
  the committed run (add `?play=kill`, `?play=naive` or `?play=secure` to the URL). Live, during
  a boot: `python3 ui/v2/capture.py --follow results/secure-events.jsonl`, then open
  http://127.0.0.1:5572. Stills: `python3 ui/v2/capture.py --refresh all` (needs Chrome or Chromium).
  The first design (`host/cluster.html`, `host/mirror.py`) is kept because the film used it.
- **The demo film** is rebuilt from the recorded runs by `python3 film/make-assets.py && python3 film/make-film.py`.

Raspberry Pi 5 (also builds; not yet run on the board):
- `make ARCH=aarch64le` builds warnd with a QNX Screen cluster and an LED and buzzer on rpi_gpio.
- `make ARCH=aarch64le CAMAPI=1` builds camd against the QNX Sensor Framework's libcamapi
  (Camera Module 3). It compiles cleanly (`-Werror`) against Sensor Framework 0.3.0, which is an
  extra SDP package (HARDWARE-BRINGUP.md step 3). It has not run on a board yet.
- Steps, wiring and PASS checks are in [HARDWARE-BRINGUP.md](HARDWARE-BRINGUP.md).

## Limitations (not yet on hardware)

- **No real camera has run.** Every result above comes from QEMU x86_64 with a simulated
  camera. The Pi 5 build (Camera Module 3 through the Sensor Framework, the Screen cluster,
  LED and buzzer) compiles for aarch64le but has not run on a board yet
  ([HARDWARE-BRINGUP.md](HARDWARE-BRINGUP.md)).
- **Synthetic faces only.** The detector is deliberately simple and explainable: PERCLOS-style
  eye closure (the share of recent frames with the eyes closed) and face position for looking
  away. Its thresholds were tuned and tested on 5000 labelled synthetic clips. No real face
  has been tried; step 9 of the bring-up is the consented real-face plan.
- **Two covert channels stay open in every image.** A compromised detector working with
  compromised infotainment can still signal through named semaphores and the SIGCONT signal
  value. Bandwidth not measured; no QNX control found for them yet (ARCHITECTURE.md §4).
- **Infotainment must not run as root in production.** In the secure image, infotainment root
  can delete camd's shm guard and so help a compromised detector publish frames through named
  shared memory. The prod image (infotainment uid 200) closes this, tested end to end.
- **Warnings only.** No interlock, no control of steering, braking or propulsion.
- **Not certified.** The design follows Art. 6(3) and 2023/2590 points 2.3 and 3.5. It is not
  certified or type-approved.
- **No performance claims.** No QNX timing or performance measurements, by licence. The only
  durations in the logs are our own test settings (how long a fault is held, a sampling window).

Why the shm guard exists: a jailed process's `shm_open` objects are visible outside the jail, and
secpol can't restrict them. QNX 8.0 kernel containers rooted at `/` and at `/proc/boot` did not
separate shared memory either (measured, not assumed; `results/experiments/`). Other residual
risks are listed in ARCHITECTURE.md §4.

More:
- [docs/CODELAB.md](docs/CODELAB.md): build the confinement step by step, with a check per step.
- [docs/VIDEO.md](docs/VIDEO.md) and [film/](film/README.md): the demo film's script and the
  assets made from the recorded runs.
- Sources, with quotes and access dates: [research/SOURCES.md](research/SOURCES.md).

Licence: Apache-2.0 ([LICENSE](LICENSE)).

Third-party material:
- Fonts in `ui/v2/assets/`: Manrope and JetBrains Mono, SIL Open Font License 1.1 (licence files beside them).
- Icons in `ui/v2/assets/icons.js`: Lucide, ISC licence (`ui/v2/assets/lucide-LICENSE.txt`).
- The road and moon artwork in `ui/v2/assets/` are AI-generated; their prompts are in the
  `*.prompt.txt` files beside them. Neither shows a camera frame or a real person.
- The film's narration is an AI voice (gpt-4o-mini-tts), disclosed on its last card; its buzzer
  sounds are synthesised from warnd's own patterns (`film/README.md`).
- Regulation text and incident reports are quoted with sources in `research/SOURCES.md`.
