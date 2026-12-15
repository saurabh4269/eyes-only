# Eyes Only codelab: a camera that can warn but can't spy (QNX 8.0 secpol)

You will take a small driver-monitoring pipeline and confine its camera frames with a QNX 8.0
security policy. At the end, even **root** in the infotainment domain can't read a frame,
and the driver warning still works when infotainment is killed. (What it does *not* close: two
covert channels between a compromised detector and compromised infotainment; step 6.) Every step ends with a check
you can run yourself in QEMU, and nothing in this codelab measures speed.

Code: this repository. Time: about an hour, most of it waiting for QEMU.

## What you need

- QNX SDP 8.0, sourced (`source ~/qnx800/qnxsdp-env.sh`) so that `qcc`, `mkifs` and
  `secpolcompile` are on the path. If you run the SDP in a container instead, set
  `QNX_WRAPPER` to a script that runs `<cmd>` in `<dir>` (`$QNX_WRAPPER <dir> '<cmd>'`);
  `tests/boot.sh` uses it.
- `qemu-system-x86_64` and Python 3 on the host.
- This repository: `make host-test` should print `CLIPS TOTAL 625/625 PASS` (a quick set;
  `tests/run-all.sh` runs 5000 clips).

## The pipeline

```
camd ──/dev/dms/cam0──▶ visiond ──/dev/dms/warn (1 byte)──▶ warnd ──▶ cluster, LED, buzzer
 (camera)               (detector)                           (warning owner)
                                         infotainment ──▶ /dev/dms/status (read only)
```

Infotainment runs as **root** in steps 1–8, on purpose. We want to show that the policy, and not
uid separation, is what keeps the frames in. Step 9 adds the production setting: infotainment as
a plain uid, on top of the same policy.

## Step 1: see the leak

Boot the image without a policy:

```sh
tests/boot.sh naive
grep -E '^(ATTACK|EXFIL|SHELL)' results/naive-console.log | grep -E 'LEAKED|TAMPERED'
```

✅ **Check:** among others, `ATTACK cam_open LEAKED read a 160x120 frame of the driver`. The
console also shows the driver's face drawn in ASCII art by the attack tool, `src/attack/peek.c`,
running as infotainment root. Root reads the camera, reads `/proc/<visiond>/as`, scans physical
RAM, and can register a fake `/dev/dms/cam0` in front of the real one.

How the tools recognise a frame: row 0 of every frame holds a fixed arithmetic sequence
(`p[i+1] = (p[i]+37) % 251`). They search for that structure, not for a marker string, so they
can't be fooled by a label they hold themselves.

## Step 2: give the camera channel a type

A secpol policy types **channels**: a channel takes the type of the process that creates it. So
start camd in its own type and say which paths that type may register:

```
type cam_t;
allow_attach cam_t { /dev/dms/cam0 /dev/dms/camctl };
```

In the boot script or slm config, launch it typed: `on -T cam_t /proc/boot/camd …` (or
`<SLM:type>cam_t</SLM:type>`).

> Gotcha: `on -T` does **not** search `PATH`. Give it a full path (`/proc/boot/...`), or the
> process quietly never starts.

## Step 3: only vision may connect, and the server checks a permission too

```
type vision_t;
allow vision_t cam_t:channel connect;            # kernel: who may open the channel at all

class dms_cam  { frames control };               # our own permission class
allow vision_t cam_run_t:dms_cam frames;         # server: what the connector may do
```

The first rule is enforced by the kernel: infotainment's `open("/dev/dms/cam0")` fails before
any message reaches camd. The second is checked by camd itself on every open
(`src/common/perm.h`):

```c
secpol_permission_t *p = secpol_get_permission(NULL, "dms_cam", "frames", SECPOL_PERM_STRICT);
...
if (secpol_check_permission(&ctp->info, secpol_type_id(), p) != 0) return EPERM;
```

Without a policy loaded, `secpol_get_policy_id()` reports `SECPOL_POLICY_ID_NO_POLICY`, and
our helper then allows everything. That is how the naive image runs **the same binaries**.

## Step 4: drop privileges after init

camd needs `pathspace` to register its paths, but only at start-up:

```
derive_type cam_t run cam_run_t;
allow cam_run_t self:ability { setuid:101 setgid:101 chroot:0 };
```

After `resmgr_attach()`, camd calls `secpol_transition_type(NULL, NULL, 0)` and becomes
`cam_run_t`, which can't register new paths. The channel it already created **keeps** the type
`cam_t`, which is why the rule in step 3 names `cam_t` for `connect` and `cam_run_t` for the
permission.

## Step 5: take away what infotainment root doesn't need

Infotainment gets only what a head unit needs:

```
allow ivi_t self:ability {
    nonroot           # the same small set whether infotainment runs as root or as a plain uid
    spawn fork prot_exec map_fixed public_channel
    channel_connect:warn_t,pipe_t,iosock_t,slogger_t
    network/jailroot
};
```

What is *absent* is the protection:
- no `xprocess_mem_read` / `xprocess_debug` (`/proc/<pid>/as`);
- no `mem_phys` (physical RAM);
- no `signal`, no `setuid`;
- no `settypeid` (it can't spawn a child as `vision_t`);
- no `pathspace` (no fake servers);
- no `mac_policy` (no `secpolpush` of a friendlier policy).

✅ **Check:** `tests/boot.sh secure`, then
`grep 'PEEK SUMMARY' results/secure-console.log` prints `leaked=0 tampered=0`.

## Step 6: assume the detector is compromised too

Now attack from inside `vision_t` (`src/attack/exfil.c`): TCP, spawning a helper, writing files
to `/dev/shmem` and `/tmp`, opening the serial console, a bulk write to warnd, and `shm_open`.
- The policy alone stops the network (no `iosock_t` connect), spawning, and the bulk write
  (warnd accepts exactly one byte below 4).
- **Jail.** visiond holds `chroot:0` (stay inside the current root, never `chroot:1`) and
  jails itself into `/dev/dms` after start-up. Only `/cam0` and `/warn` resolve after that.
- **The last hole was named shared memory.** `shm_open("/x")` inside the jail creates
  `/dev/shmem/dev/dms/x` in procnto's namespace, where root outside can `mmap` it. We found no
  secpol rule, ability or procnto option for named shm. The fix is a **guard**: camd, while
  still root and before visiond exists, creates an empty mode-0 shm object named `/dev/dms`.
  Every name below it then fails with EACCES, including `../` escapes.

> Gotcha: scan shared memory with `mmap`, not `read()`. Our first scanner used `read()`, saw
> nothing, and would have let us claim a fix that wasn't there.

✅ **Check:** `grep 'EXFIL SUMMARY' results/secure-console.log` prints `leaked=0`.
- Residual: infotainment **root** could delete the guard first, to help a compromised detector.
  Step 9 closes that by running infotainment as a non-root uid.
- Kernel containers did **not** help: their shm still lands in the global namespace.
- Round 2 (`src/attack/adv.c`) found two more covert channels the guard can't reach. Named
  semaphores live in a flat namespace: `/dev/sem/dev/dms` and `/dev/sem/dev/dms/x` are two
  unrelated entries, so a guard named `/dev/dms` blocks nothing (`adv semprobe` checks it). A SIGCONT
  sent with `sigqueue` carries a value inside the shared session. Both are listed as open
  in `ARCHITECTURE.md` §4.

## Step 7: never silence

Confinement is worthless if a failure makes the warning go quiet:
- warnd starts in UNAVAILABLE and has a 1-second watchdog on visiond.
- visiond reports UNAVAILABLE on a camera error, a read timeout, a frozen or repeated frame,
  or a covered lens.
- slm restarts any component that dies.
- warnd owns its own outputs (cluster, LED, buzzer), so nothing goes through infotainment.

✅ **Check:** the harness kills infotainment with `kill -9`, then closes the mock driver's eyes:
`TEST new_warning_while_ivi_dead PASS (DMS DROWSY)`.

## Step 8: let the system tell you its platform rules

You don't write the rules for the serial driver, `io-sock`, `pipe` or `slogger2` by hand. Boot
once in learning mode:
1. Install `libsecpol-gen.so.1` as `libsecpol.so.1` and start `secpolgenerate -u -t 100`.
2. Run the functional tests.
3. Dump `/dev/secpolgenerate/policy`.

Review the output, keep the platform rules, and write the security-relevant rules yourself. Our
learned file is `results/gen-policy.txt`.

> Gotchas we hit:
> - slm needs `allow_attach default { /dev/slm };`.
> - A non-root process in a type that lacks the `nonroot` ability has no abilities at all and
>   can't even exec.
> - A policy pushed after boot doesn't type servers that are already running. Push it first.

## Step 9: production setting, infotainment not root

The same policy, with slm starting infotainment as uid 200 instead of root
(`image/mkbuild.py`, variant `prod`). Infotainment's type gives it the same small ability set
either way, because `nonroot` is in the list from step 5. What changes is plain file
permissions: camd's guard is root-owned with mode 0, so uid 200 can't delete it.

```sh
tests/boot.sh prod
grep -E 'infotainment started|^TEST prod_|^SHMLAB (unlink|shm_open)|shmem_after_guard_attack' results/prod-console.log
```

✅ **Check:**
- Every `IVI| infotainment started … uid=200`, at boot and after slm restarts it.
- `SHMLAB unlink DENIED`, then `TEST prod_guard_survives PASS`.
- The compromised detector's `SHMLAB shm_open DENIED`, then `TEST prod_shm_channel_closed PASS`
  (the mmap scanner, run as infotainment, finds no frame).

## Step 10: run everything

```sh
tests/run-all.sh        # host clips + naive + secure + prod, writes results/SUMMARY.md
```

✅ **Check:** exit code 0. The secure and prod rows show 0 leaked, 0 tampered and 0 exfil. The
naive row shows the same binaries leaking. In the round-2 table, secure and prod show only
`DENIED`, `NONE` (no such service in the image, e.g. message queues) and `PASS`, except for
the documented residuals:
- `v_sigqueue_ivi LEAKED` and `i_sem_open SHARED`, in every image;
- `i_signal_slm TAMPERED`, on secure only (infotainment root).

The gate in `run-all.sh` fails on anything else.

## Where to go next

- Real hardware (Pi 5, Camera Module 3, HDMI, LED, buzzer): `HARDWARE-BRINGUP.md`.
- Why each rule exists, and what is still open: `ARCHITECTURE.md`.
