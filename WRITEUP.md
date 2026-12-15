# Eyes Only: a driver-monitoring camera that can warn but can't spy

QNX Global Hackathon · Automotive & Mobility · QNX 8.0

**Target:** QNX 8.0 on QEMU x86_64 with a simulated camera and a stand-in infotainment program.
Built with `qcc` from QNX SDP 8.0. Raspberry Pi 5 (aarch64le, Camera Module 3): **also builds**,
real camera back end included; it has a bring-up checklist and has not run on the board yet.
**Film:** [film/closed-loop-qemu.mp4](film/closed-loop-qemu.mp4) (2 min).
**Reproduce:** `tests/run-all.sh` (see README.md).

## The problem

A tired driver late on a long road is exactly who a driver-monitoring camera is for. From
7 July 2026, every new car registered in the EU must have an advanced driver distraction
warning (Regulation (EU) 2019/2144, Art. 6(1)(d); new types since 7 July 2024). In practice
that means a camera on the driver's face for the whole drive.

The law is already clear about the footage:
- Art. 6(3): the data must not be retained beyond what's needed "within the closed-loop
  system", must "not be accessible or made available to third parties at any time", and must be
  "immediately deleted after processing".
- Delegated Regulation 2023/2590, point 2.3.1: the system may use camera data, but "it forbids
  the identification of the person".

Two things make this hard in a real car:
1. **Shared computers.** The camera software usually shares a computer with infotainment:
   apps, updates and a network connection, which is the most exposed code in the car. If that
   code is compromised, what stops it from reading the camera?
2. **Silent failures.** If infotainment crashes, or the camera is covered or unplugged, the
   warning must not just go quiet.

Car-camera footage has escaped before. Reuters (6 Apr 2023) reported Tesla employees sharing
recordings from customers' car cameras. In 2025, 404 Media reported that a hacker reached a
dashcam company's video store, inward-facing clips included. Sources and quotes are in
[research/SOURCES.md](research/SOURCES.md).

## What we built

A small driver-monitoring pipeline, three processes plus infotainment, confined by QNX 8.0:

```
camd ──/dev/dms/cam0──▶ visiond ──/dev/dms/warn (1 byte)──▶ warnd ──▶ cluster, LED, buzzer
(camera)                (detector)                          (warning owner)
                                     infotainment ──▶ /dev/dms/status (read only: 4 words)
```

- **camd** is the camera resource manager. In QEMU it is a mock camera with a synthetic face and
  fault injection (unplug, freeze, stall, lens cover). On the Pi it uses the Sensor Framework
  (libcamapi).
- **visiond** is the detector, plain C and explainable. Drowsiness is PERCLOS-style eye closure
  (the share of recent frames with the eyes closed) against a per-driver baseline; distraction is gaze-away by face position. It also checks for
  frozen, repeated, blocked and missing frames. It passes 5000 of 5000 labelled synthetic clips (`tests/run-all.sh`), including a detector restarted while the eyes are closed.
- **warnd** owns the warning. It starts in UNAVAILABLE, watches visiond with a 1-second
  watchdog, and drives the cluster, an LED and a buzzer by itself. Infotainment can only
  read its four-word status line, which changes at most once per second.
- **slm** (the QNX System Launch and Monitor) starts everything and restarts whatever dies.

Outside the camera domain, the only readable thing is four words: `OK`, `DROWSY`,
`DISTRACTED`, `UNAVAILABLE`. That holds even for code running as **root** in infotainment.
Every measured attempt by infotainment alone to read a frame was refused, and so was every
exfiltration route we tried from a compromised detector, except two. A *compromised* detector
working with compromised infotainment code can still pass data through two covert channels
(named semaphores, and the 32-bit value a SIGCONT signal carries; our test sends two frame
bytes per signal). Their bandwidth was not measured. See below.

## How QNX makes it work

All the confinement is QNX 8.0 **secpol** (`policy/closed-loop.policy`), plus the microkernel's
rule that every service is a channel that you connect to:

- **Typed channels.** camd runs as `cam_t`, so its channel is a `cam_t` channel. Only
  `vision_t` may connect to it (`allow vision_t cam_t:channel connect`). Infotainment's
  `open("/dev/dms/cam0")` fails in the kernel, before camd sees a message.
- **Our own permission classes.** `dms_cam {frames control}` and `dms_warn {report status}`
  are checked by camd and warnd on every open (`secpol_check_permission`). Connecting to a
  channel is not enough to read frames.
- **Type transitions.** After registering its paths, camd becomes `cam_run_t`
  (`secpol_transition_type`). It can no longer register paths, and it drops to uid 101.
- **Jails.** camd and visiond chroot themselves into `/dev/dms` (`chroot:0`). Under a policy,
  failing to do so is fatal.
- **What infotainment can't do.** `ivi_t` gets the abilities a head unit needs and nothing
  that reaches the camera. Absent are reading or debugging other processes, physical memory,
  signals to the DMS processes, setuid, spawning as another type, registering paths, and
  pushing a new policy.
- **The rules were learned, then reviewed.** One boot under `secpolgenerate` produced the
  platform rules. We wrote the security rules by hand.
- **Fair comparison.** The same binaries run without a policy: our permission helper allows
  everything when no policy is loaded. So the naive image differs only by `secpolpush` and the
  launch types.

## Results (recorded QEMU runs, `results/SUMMARY.md`)

| image | functional tests | infotainment attacks leaked | tampered | refused | compromised-detector exfil |
|---|---|---|---|---|---|
| naive (no policy, infotainment root) | 26/26 | 7 | 11 | 0 | 6 of 9 ways work |
| secure (policy, infotainment root) | 27/27 | **0** | **0** | 20 | **0 of 9** |
| prod (policy, infotainment uid 200) | 28/28 | **0** | **0** | 20 | **0 of 9**, shm channel closed end to end |

"Refused" counts DENIED results. Two infotainment checks are neither: reading the status line (allowed
by design, a control) and a shared-memory scan that found no frame.

- **Functional tests.** Warnings, `kill -9` of infotainment (then a *new* warning while it is
  dead), slm restarts, unplug, freeze, stall and lens cover → UNAVAILABLE, crashes of camd and
  visiond, and LED patterns read back from the GPIO server.
- **The 15 infotainment attacks**, plus shell variants: physical-RAM scan, reading
  `/dev/dms/cam0`, `/proc/<pid>/as` read and debug, signals, setuid to vision, spawning as
  `vision_t`/`cam_t`, fake camera and warning servers, spoofing an OK, `slmctl stop`,
  `secpolpush`.
- **The 9 exfiltration routes** from a compromised detector: TCP, a spawned helper, file drops,
  named shared memory, serial ports, the status line, and a bulk write to warnd.
- **How a leak is detected.** By structure: row 0 of every frame is a fixed arithmetic
  sequence. Scanners map memory (`mmap`) as a real attacker would.

**Round 2** (`ADV` lines; own table in `results/SUMMARY.md`) added newer routes and combined
faults. Vision tried a message queue, a named semaphore, a signal value, the slogger2 system log, camd's camctl
fault-injection channel,
priority, the clock and out-of-vocabulary warning bytes. Infotainment tried priority, lowering warnd, signalling slm, I/O
privilege and the clock. The 16 combined-fault checks kill camd, visiond and warnd
mid-warning, kill camd twice, freeze the camera while drowsy, and kill camd and infotainment
together.
- **Tampering (10 attempts):** naive 5 succeed, secure 1, prod 0.
- **With the policy:** every tampering attempt is refused, except that infotainment *root* may
  signal slm. Both are uid 0, so no ability is checked; the prod image refuses it. The
  status-line rate bound held under flooding, and all 16 combined-fault checks pass.
- **A real bug, found and fixed (round 3):** a detector restarted while the driver's eyes
  were closed learned "closed" as its baseline and reported OK. It now waits for open eyes and
  shows UNAVAILABLE until then (`results/experiments/round3-restart-finding.md`).
- **What round 2 found:** two covert channels between a compromised detector and cooperating
  infotainment code, open in every image.
  - **Named semaphores.** Their namespace is flat, so a guard can't block them.
  - **SIGCONT with a `sigqueue` value.** It reached infotainment (another uid) because slm starts
    both in one session; started in separate sessions (no policy) it was refused. Our attempts
    to put infotainment in its own session were refused under the policy.

  Both are in ARCHITECTURE.md §4 with exactly what was tried.

Without the policy, the attack tool draws the driver's face in ASCII on infotainment's
terminal. With the policy, every line says DENIED. Both are in the film, replayed from the logs.

## What we found along the way (the honest part)

- **Named shared memory is the gap secpol doesn't cover.** A jailed process's `shm_open("/x")`
  creates `/dev/shmem/dev/dms/x` in procnto's global namespace, and no secpol rule applies to
  it. Our first scanner used `read()`, saw nothing, and would have let us claim a fix that wasn't
  there. The mmap scanner found the leak.
- **The fix is an shm guard.** Before visiond exists, camd (still root) creates an empty,
  mode-0, root-owned object named `/dev/dms`. Every name under the jail then fails with EACCES,
  `../` included. We measured the alternatives in their own experiments (`LAB` table in
  `results/SUMMARY.md`):
  - umask: undone by `umask(0)`;
  - QNX 8.0 kernel containers: their shm still lands in the global namespace.
  Only the guard changed the measured result.
- **Two covert channels found in round 2 are still open:** named semaphores and SIGCONT
  signal values. Using either needs both a compromised detector and cooperating infotainment
  code. We found no QNX control for them in the time available. The cheap mitigations we
  tried are measured in `results/experiments/covert-channel-mitigations.md`:
  - **SIGCONT:** slm's own `launch="session"` closes the SIGCONT channel *without* a policy (a
    separate experiment run, not the committed naive log, which uses the normal launch and shows
    `LEAKED`; the run's lines are in that file). Under our policy, slm can't start infotainment that way,
    even with the `session` ability and console access granted. The missing rule isn't found yet.
  - **Named semaphores:** secpolcompile has no class or ability subrange for them.
- **Residual risk.** In the secure demo image, infotainment *root* could delete the guard
  first, helping a compromised detector. That is why the **prod** image runs infotainment as
  uid 200. There, the delete is refused and the named-shm channel is closed end to end.
- **Gotchas we hit, documented in [docs/CODELAB.md](docs/CODELAB.md):**
  - a channel keeps its creator's type after a type transition;
  - `on -T` needs a full path;
  - a non-root process in a type without `nonroot` has no abilities at all;
  - a policy pushed after boot doesn't type servers that are already running.

## Limitations (not yet on hardware)

- **No real camera has run.** Everything here ran in QEMU x86_64 with a simulated camera. The
  Pi 5 build (Camera Module 3 through the Sensor Framework) compiles for aarch64le but has not
  run on a board yet.
- **Synthetic faces only.** The detector's thresholds were tuned and tested on synthetic clips;
  it has not seen a real face. HARDWARE-BRINGUP.md step 9 is the protocol for that.
- **Two covert channels stay open** in every image: named semaphores and the SIGCONT signal
  value, between a compromised detector and compromised infotainment. Bandwidth not measured.
- **Warnings only.** No interlock, no control of steering, braking or propulsion.
- **Not certified.** The design follows Art. 6(3) and 2023/2590 points 2.3 and 3.5. It is not
  certified or type-approved.
- **Not addressed:** timing side channels, and the trusted base (procnto, slm, the DMS
  processes, drivers with `mem_phys`).
- **No performance claims.** We publish no QNX timing or performance measurements, by
  licence; we report only pass/fail and counts. The only durations in the logs are our own
  test settings (how long a fault is held, a test's sampling window).

## What's next

1. **Raspberry Pi 5 bring-up.** Camera Module 3 through the Sensor Framework (the download
   needs a myQNX login), warnd's Screen cluster on HDMI, and the LED and buzzer on rpi_gpio. All
   of it is written and cross-compiles for aarch64le, the real-camera back end included
   (`CAMAPI=1`, against Sensor Framework 0.3.0); none of it has run on a board yet; [HARDWARE-BRINGUP.md](HARDWARE-BRINGUP.md) has a PASS
   check per step.
2. **Real faces.** A labelled real-clip set with consenting drivers.
3. **Closing the two covert channels.** Find the rule that lets slm's `launch="session"` start
   a typed component (it works without a policy). For named semaphores, ask QNX about type
   controls in procnto.
4. **Closing the shared-memory gap at its source.** A procnto that restricts named shm by type,
   or vision on its own core under the QNX hypervisor.

## How the film was made

- QNX 8.0 runs in QEMU x86_64, and a simulated camera (a synthetic face) stands in for
  Camera Module 3.
- Infotainment is a small stand-in program (`src/ivi/ivi.c`) with root powers, not a real head
  unit.
- The cluster is drawn on the host from warnd's output on the guest's cluster serial port. On
  the Pi, warnd draws it with QNX Screen.
- The cluster and terminal shots are replays of the recorded runs in `results/`, at viewing
  pace. One timing figure was trimmed from a log line; `film/README.md` lists every edit.
- The beeps are re-created from warnd's buzzer pattern.
- The narration is an AI voice, checked by transcription against `film/narration.txt`.

## Repository

Start with `README.md`, then read:
- `ARCHITECTURE.md` (design, evidence, residual risks);
- `policy/closed-loop.policy`;
- `src/` (camd, visiond, warnd, infotainment stand-in, attack tools);
- `image/` (IFS builder and in-guest harness);
- `tests/` (`boot.sh`, `run-all.sh`, host clip tests);
- `host/` (QEMU runner and cluster UI);
- `film/`.

Licence: Apache-2.0 (`LICENSE`).
