# Closed Loop: architecture

A driver-monitoring camera that can warn but can't spy. The camera frames stay inside two
processes. From outside them, the rest of the car can read only four words: OK, DROWSY,
DISTRACTED, UNAVAILABLE. Two covert channels (bandwidth not measured) stay open between a compromised detector and
compromised infotainment (§4, residuals 6 and 7).
Warnings only: nothing here touches steering, braking or propulsion.

## 1. Processes and domains

```
                 frames (19 224-byte MsgReply copies)              1 byte, value < 4
 camera ──▶ camd (cam_t, uid 101) ──/dev/dms/cam0──▶ visiond (vision_t, uid 102) ──/dev/dms/warn──▶ warnd (warn_t, uid 103)
            jailed: chroot /dev/dms                   jailed: chroot /dev/dms,                       │  │  │
                                                      stdio /dev/null                                │  │  └─▶ /dev/dms/status  "DMS DROWSY\n"
                                                                                                     │  │       (read-only, changes ≤ 1×/s)
                                                                                                     │  │            ▲
                                                                                                     │  └─▶ LED + buzzer (rpi_gpio)
                                                                                                     └────▶ cluster: Screen window (Pi HDMI)
                                                                                                            or serial line (QEMU → host mirror)
 infotainment (ivi_t, uid 0 = ROOT) ── reads /dev/dms/status only ──────────────────────────────────────────────┘
 slm supervises all four and restarts any that dies
```

| Process | Type | Runs as | May | May not |
|---|---|---|---|---|
| `camd`, the camera driver (mock in QEMU, libcamapi on the Pi) | `cam_t` → `cam_run_t` | root for attach, then uid 101 | serve `/dev/dms/cam0` + `/dev/dms/camctl`; on the Pi, connect to the `sensor` service | serve any other path once running |
| `visiond`, the detector | `vision_t` | uid 102 | connect to `cam_t` with the `dms_cam:frames` permission; send `dms_warn:report` to warnd | use the network, spawn, fork, signal, reach the console, see any path outside `/dev/dms` |
| `warnd`, the warning owner | `warn_t` → `warn_run_t` | root for attach, then uid 103 | drive the cluster port, the LED, the buzzer and its Screen window | read frames (it never gets more than one byte) |
| `ivi`, infotainment | `ivi_t` | **uid 0 (root)** | spawn, fork, network, pipes, logs; read the status line | anything else; see §3 |
| `slm` | default | root | start and restart the four | |

Infotainment runs as root on purpose. The claim is that the **policy** is what protects frames,
not uid separation. The same binaries in an image without the policy (`naive`) leak; see §4.

## 2. The mechanisms (all QNX 8.0 secpol)

- **Channel typing.** A channel gets its creator's type. `camd` creates `/dev/dms/cam0` as `cam_t`.
  The policy has one `allow ... cam_t:channel connect` for the vision side, and one for the QEMU
  test harness that plays the outside world. Infotainment's `open()` fails before any message
  reaches camd.
- **Custom permissions checked by the servers.** `class dms_cam { frames control }` and
  `class dms_warn { report status }`. camd and warnd call `secpol_check_permission()` on every
  open. So even a process allowed to connect gets only the operations its type holds.
  Infotainment can read the status line but can't report to warnd.
- **Type transitions.** `derive_type cam_t run cam_run_t` (same for warnd).
  `secpol_transition_type()` after attach drops `pathspace` and `settypeid`. A compromised
  camd can't register new paths or start processes in other domains.
- **Abilities withheld from infotainment root:** `xprocess_mem_read`/`xprocess_debug` (no
  `/proc/<pid>/as`), `mem_phys` (no physical-RAM scan), `signal`, `setuid`, `settypeid`
  (cannot spawn as `vision_t` or `cam_t`), `pathspace` (cannot put a fake `/dev/dms/cam0` in
  front of the real one), `mac_policy` (cannot push another policy), and slm's own `slm { query control }` check
  refuses its control commands.
- **chroot jail for the pixel holders.** visiond and camd hold the `chroot:0` ability (stay
  inside the current root) and never `chroot:1`. After init they jail themselves into
  `/dev/dms`, so only `/cam0` and `/warn` resolve. With a policy loaded, a failed jail is fatal
  (fail closed). Without a policy, a non-root process can't chroot and runs unjailed; the naive
  image shows that.
- **A narrow output.** warnd accepts exactly one byte with a value below 4, so anything else
  fails with EINVAL. It republishes the status line at most once per second. That caps any
  covert channel through warnd at 2 bits per second (4 states, ≤ 1 change per second).

## 3. Never silence

| Fault | Who notices | What the driver sees |
|---|---|---|
| infotainment killed | nobody needs to; warnd doesn't depend on it | warnings keep working; slm restarts infotainment |
| camera unplugged / sensor error (EIO) | visiond | UNAVAILABLE |
| camera stalls (no frame) | visiond's read timeout | UNAVAILABLE |
| frozen feed (same frame or same sequence number) | detector | UNAVAILABLE |
| lens covered / no light / glare | detector (mean or contrast) | UNAVAILABLE |
| camd crashes | visiond (EIO), slm restarts camd | UNAVAILABLE, then OK |
| visiond crashes | warnd's 1 s watchdog, slm restarts visiond | UNAVAILABLE, then OK |

warnd starts in UNAVAILABLE. It only shows OK after it hears from visiond. That follows the
failure-warning requirements of the EU delegated acts: DDAW 2021/1341 point 3.5, and ADDW
2023/2590 point 3.5.1.3, which covers "no light is measured by the sensor"
(`research/SOURCES.md` §2). This is a design aim, not a type-approval claim.

## 4. Evidence (QEMU, mock camera)

`tests/run-all.sh` builds and boots three images and writes `results/SUMMARY.md`. All three use
the same binaries and launch order.
- **naive**: no policy. Infotainment runs as root.
- **secure** (the demo configuration): the policy, and infotainment still runs as **root**. It
  differs from naive only by `secpolpush` and the `on -T` / `<SLM:type>` launch types.
- **prod** (the production recommendation): the same policy, with slm starting infotainment as
  **uid 200**. Every attack is run as that uid (`on -T ivi_t -u 200:200`).

Attack tools (`src/attack/`):
- `peek`, run as **infotainment root**, tries 15 vectors, plus one positive control (reading the status line):
  - read frames: physical-memory scan, `/dev/dms/cam0`, `/proc/<visiond>/as`
  - debug-stop visiond
  - signal the three DMS processes
  - become vision with setuid, or spawn into `vision_t` / `cam_t`
  - put fake `cam0`/`warn` servers in front of the real ones
  - spoof an OK
  - scan `/dev/shmem`
- Shell attacks cover `dd` of cam0, driving the mock camera, killing visiond, `slmctl stop`,
  pushing a policy and `on -T vision_t`.
- `exfil` runs **inside the vision domain** (what compromised detector code could do). It
  tries TCP, spawning a helper, file drops, `shm_open`, the serial ports, the status line and
  a bulk write to warnd.

A frame is detected by its structure, not by a marker string: row 0 carries a fixed
arithmetic sequence. So the attack tools can't be fooled by their own copy of a label.

**Round 2** (`src/attack/adv.c`, harness section ADV; own table in `results/SUMMARY.md`):
- **From compromised vision (jailed):** POSIX message queue, named semaphore, a signal value
  sent to infotainment, a direct connection to slogger2, freezing the camera through camctl,
  top priority, setting the clock.
- **From infotainment:** reading vision's queue and semaphore, top priority, lowering warnd's
  priority, signalling slm, I/O privilege, setting the clock.
- **The covert-channel bound:** vision floods warnd with alternating states while infotainment
  samples the status line. It must change at most once per second.
- **Never silence under combined faults:** camd killed in the middle of a DROWSY warning, a
  freeze while DROWSY, and camd killed while infotainment is also dead.

With the policy, every tampering attempt is refused, the rate bound holds, and every
combined-fault check passes. Two covert channels stay open in every image (residuals 6 and 7
below). Signalling slm stays open only while infotainment runs as root (residual 8).

### Residual risks (honest list)

1. **Named shared memory from a compromised vision process: narrowed, closed only with a
   non-root infotainment.** A process jailed into `/dev/dms` that calls `shm_open("/x")` gets
   the object `/dev/shmem/dev/dms/x` in procnto's namespace, where other processes can map it.
   secpol has no rule for named shared memory (procnto serves it, and everyone must be able to
   connect to procnto). The honest pipeline never uses it: before any attack, the mmap scanner
   finds no frame bytes in `/dev/shmem` (`LAB lab_honest_pipeline NONE`).
   **Fix shipped: the shm guard.** Before visiond exists, camd (still root, not yet jailed)
   creates an empty, mode-0, root-owned object named `/dev/dms`, so the jail's whole shm
   prefix is a file, not a directory. Every `shm_open` from inside the jail then fails with
   EACCES, `../` names included. If the guard can't be placed under a policy, camd refuses
   to serve frames, so the driver sees MONITOR UNAVAILABLE.
   Experiments (`src/attack/shmlab.c`, harness section LAB, secure image). The attacker is a
   worst case: mode 0666, then `fchmod` 0666, then `umask(0)`. The scanner maps objects, as
   an attacker would:

   | experiment | attacker's `shm_open` | infotainment root reads a frame | infotainment uid 200 reads a frame |
   |---|---|---|---|
   | e0 no guard (jail only) | succeeds | yes | yes (attacker chose 0666) |
   | e1 launcher sets umask 077 | succeeds: `umask(0)` is not refused for a non-root `vision_t`, so the attacker undoes it | yes | yes |
   | e2 guard in place | **EACCES** (also for `/../../x`) | no | no |
   | e2b guard, but infotainment **root** deletes it first | succeeds | yes | yes |
   | e2c guard, infotainment **uid 200** tries to delete it | **EACCES**, as its unlink is refused | no | no |
   | e3 vision spawned in a QNX 8.0 container (`container_create`, root `/`), then jailed | succeeds; object in the global `/dev/shmem/dev/dms/` | yes | yes |
   | e3d container rooted at `/proc/boot` (static helper, synthetic frame) | succeeds; object at `/dev/shmem/proc/boot/` | yes | yes |

   What this means:
   - **Containers don't help here.** A QNX 8.0 kernel container's root works like a chroot
     prefix. Its named shm is still in the one global namespace, and global root maps it.
   - **umask can't be locked** against a non-root `vision_t` with the policy as written.
   - **With infotainment as a non-root uid, the guard closes the channel.** That is the
     configuration we recommend for production, and the `prod` image tests it end to end:
     each infotainment start, slm restarts included, reports uid 200 (`grep 'infotainment started' results/prod-console.log`; `tests/run-all.sh` fails otherwise). Its
     `shm_unlink` of the guard is refused (`TEST prod_guard_survives`). The compromised
     detector's 0666 `shm_open` then fails, and the mmap scanner, run as infotainment, finds no
     frame (`TEST prod_shm_channel_closed`).
   - **With infotainment as root** (the demo configuration, chosen to show that the policy, not
     uids, protects the camera), the guard stops a passive reader. A cooperating reader can
     still delete it: QNX 8.0 has no ability that stops root unlinking a shm object (even
     a plain `rm -rf /dev/shmem/dev/dms/*` as root removed it in one of our runs). That attack
     needs both a compromised detector **and** cooperating code in infotainment root, acting
     in sequence.
   - Not pursued: "visiond uses only anonymous shm / fd passing". visiond already uses no
     shared memory at all (frames come by message from camd). The leak needs a *compromised*
     visiond, which can call `shm_open` whatever the honest code does.
   - **Ideas not tried:** running vision on its own core under the QNX hypervisor; a procnto
     build that restricts shm by type (needs QNX).
2. **Trusted base.** procnto, slm, camd, visiond, warnd, and any driver holding `mem_phys`.
3. **Timing channels** (CPU or cache contention) are not addressed.
4. **On the Pi**, a policy pushed after boot leaves already-running servers (`sensor`,
   `screen`, `rpi_gpio`) untyped. The demo image must type them from boot; see
   `HARDWARE-BRINGUP.md` step 7.
5. **The detector is simple** (eye-band darkness against a per-driver baseline, PERCLOS over 30
   frames, gaze-away by face position). It passes 3800 labelled synthetic clips (19 scenarios × 200 random faces). It has not been
   tested on real faces yet; `HARDWARE-BRINGUP.md` step 9 is the protocol for that.

6. **Named semaphores: a covert channel (found in round 2, open).** A jailed `sem_open("/x")`
   creates a semaphore that infotainment opens as `/dev/dms/x` (`i_sem_open SHARED` in all three
   images). `/dev/sem` is a flat namespace: the name is one entry, `dev/dms/x`. So the trick that
   closed named shm doesn't work here. The harness checks it on every run (`ADV semprobe`):
   as root it places a mode-0 semaphore named `/dev/dms`, and root can still create
   `/dev/dms/probe` below it. `/dev/sem` lists the guard as the single entry `dev/dms`. camd
   therefore places no semaphore guard. We
   found no secpol rule or ability for named semaphores. secpolcompile rejects every form we
   tried: no `sem` class, and no `sem` subrange on `pathspace`, `path_trust` or `mem_global`.
   `procmgr.h` lists no semaphore ability (`results/experiments/covert-channel-mitigations.md`). A semaphore carries a counter, not a
   buffer. Using it needs a compromised detector **and** cooperating infotainment code. Its
   bandwidth was not measured.
7. **SIGCONT with a value: a covert channel (found in round 2, open).** Measured: SIGCONT from
   jailed vision (uid 102) reaches infotainment (another uid) when both are in one session, and
   is refused when they are in separate sessions (experiment A below). `sigqueue()` attaches a 32-bit value, and
   jailed vision → infotainment succeeded in all three images (`v_sigqueue_ivi`), because slm
   starts both in one session. Reading the value needs a handler in infotainment, so this too
   needs both sides compromised. We tried three fixes, and each failed with EPERM under the
   policy:
   - `setsid()` in the jailed processes (they are already process-group leaders);
   - starting infotainment in its own session with `POSIX_SPAWN_SETSID`;
   - `fork` + `setsid` in a launcher, even with the `session` ability granted to `ivi_t`.

   We then tried slm's own session launch (`<SLM:command launch="session">` with
   `<SLM:tty>`). **Without a policy it closes the channel** (`v_sigqueue_ivi DENIED`
   in a separate naive run with this launch; the committed naive log uses the normal launch). Under our policy, slm can't start the component: "Error while
   starting component 'ivi': Operation not permitted". That held even with `session` and
   `channel_connect:console_t` granted to `ivi_t`. Log lines are in
   `results/experiments/covert-channel-mitigations.md`. The next step is to find the policy
   rule that slm's session launch needs.
8. **Infotainment root may signal slm** (`i_signal_slm TAMPERED`, secure image only). Both run
   as uid 0, and same-uid signals need no ability. Killing slm would stop all restarts. The
   warning would not go silent: warnd's watchdog still turns a dead detector into UNAVAILABLE.
   With infotainment as uid 200 (the prod image) this is refused.

## 5. Files

| Path | What |
|---|---|
| `src/camd/` | camera driver: mock scenes, fault injection, libcamapi backend |
| `src/vision/` | detector and visiond |
| `src/warn/` | warnd and its backends (`out_line`, `out_gpio`, `out_screen`) |
| `src/ivi/` | infotainment stand-in |
| `src/attack/` | `peek` (infotainment root), `exfil` (compromised vision), `adv` (round 2), `shmlab` and `shmdrop` (named-shm experiments) |
| `src/tools/fakegpio.c` | rpi_gpio stand-in for QEMU, so the LED can be checked from outside warnd |
| `policy/closed-loop.policy` | the policy; `pi5-additions.policy` is a DRAFT of the Pi's service rules, to be confirmed by a learning boot on the board |
| `image/` | IFS generator (`mkbuild.py`), in-guest test harness, Pi 5 launcher |
| `host/` | QEMU runner, cluster UI (`cluster.html`) and its mirror server |
| `tests/` | labelled clips, `boot.sh`, `run-all.sh` |
