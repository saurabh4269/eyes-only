# Closed Loop: hardware bring-up (Raspberry Pi 5 + Camera Module 3 + HDMI + LED/buzzer)

## First 10 minutes

From a flashed QSTI SD card and a built repository to the first status line. Each step is
detailed below; stop at the first FAIL.

| # | Do | PASS when |
|---|---|---|
| 1 | Boot the Pi with camera, HDMI, LED and buzzer connected; log in; `ifconfig` | you have its IP address and a shell prompt |
| 2 | `sudo use -i /proc/boot/procnto-smp-instr \| grep TAGID` | it starts with `QNXOS_805` |
| 3 | `ls /dev/sensor/camera3 /dev/gpio/msg` | both exist |
| 4 | `camera_mux -n 1 -u 3` (Ctrl-C to stop) | you see yourself on the HDMI monitor |
| 5 | On the host: `make ARCH=aarch64le CAMAPI=1` | 11 programs in `build/aarch64le/`, no warnings |
| 6 | Copy them over (step 4 below), then on the Pi: `ls closed-loop \| wc -l` | prints `9` |
| 7 | On the Pi: `cd closed-loop && sudo ./run.sh --camera mock`, then `sleep 3; cat /dev/dms/status` | prints `DMS OK`, and the cluster appears on HDMI |

Then continue at step 5 (real camera) below.

Everything else already runs and passes in QEMU with the mock camera (`tests/run-all.sh`).
This file covers the rest: plug in the hardware, run each step, and tick each check.
Each step has a **PASS** line. Stop at the first FAIL and use its "if it fails" note.

Facts marked *(research)* come from `research/PI5-CAMERA.md`, with sources. Facts marked
*(check on board)* have not been seen on real hardware yet.

**Status: not yet run on a board.** The submission target is QEMU x86_64. Everything below is
written and cross-compiles, the real-camera back end included (`CAMAPI=1`, against Sensor Framework
0.3.0.00207); none of it has been seen working on a Pi.

**What you need besides the parts (step 0):**
- A host computer (Linux or macOS were used here) with **QNX SDP 8.0** installed and licensed
  (a free non-commercial licence from myQNX works), `git`, `make`, a C compiler, `ssh` and `scp`.
- A **myQNX account**, for the QNX Everywhere QSTI download and the Sensor Framework packages (step 3).
- The Pi and the host on the **same network** (Ethernet is simplest: the QSTI's Wi-Fi setup is
  extra work).
- About 2 hours for steps 1–8, plus a second person for step 9.

### Checklist (tick as you go; record pass/fail counts, never timings)

| Step | PASS when | ☐ |
|---|---|---|
| 1 Boot QSTI | TAGID `QNXOS_805…`; `sensor`, `screen` running; `/dev/sensor/camera3`, `/dev/gpio/msg` exist | ☐ |
| 2 Smoke | LED lights, buzzer beeps, live camera view on HDMI | ☐ |
| 0 Host | `make host-test` prints `CLIPS TOTAL 625/625 PASS` | ☐ |
| 3 Build | `make ARCH=aarch64le CAMAPI=1` with no warnings; 11 programs; camd linked to libcamapi | ☐ |
| 4 Deploy | `ls closed-loop` on the Pi lists all 9 files | ☐ |
| 5 Run, no policy | status OK → DROWSY → DISTRACTED → OK, mock then real camera; ring dashed red | ☐ |
| 6 Never silence | every loss → `DMS UNAVAILABLE`, slow LED blink, one beep; OK again after recovery | ☐ |
| 7a/7b Policy | warnd says `policy ACTIVE`; ring solid green; 7b: `sensor`/`screen`/`rpi_gpio` typed | ☐ |
| 8 Attacks | `PEEK SUMMARY leaked=0 tampered=0`; both `dd` fail; naive control leaks | ☐ |
| 8b Round 2 | `ADV` lines match the QEMU table (`results/SUMMARY.md`), message queues included | ☐ |
| 9a Calibration | 5+ consenting people: open median ≥ 0.03, closed ≤ 0.013; restart while closed never says OK | ☐ |
| 9 Real clips | table in `results/pi5-clips.md` with counts | ☐ |

## 0. Parts

| Part | Note |
|---|---|
| Raspberry Pi 5 (4 or 8 GB) + official 27 W USB-C supply | |
| microSD card, 16 GB or more | for the QNX Quick Start Target Image (QSTI) |
| Camera Module 3 (IMX708) | the **NoIR** variant plus an 850 nm IR lamp is what you would use at night; the standard one is fine for the demo |
| **Pi 5 camera cable (22-pin to 15-pin)** | Pi 5 has the small 22-pin connectors; the cable that comes with the camera is 15-pin on both ends and does **not** fit |
| micro-HDMI to HDMI cable + monitor | port HDMI0 (next to USB-C) |
| 1 LED (amber or red) + 330 Ω resistor | on GPIO16 |
| 1 active 3.3 V buzzer **module** (with its own transistor) | on GPIO20; a bare buzzer can draw more than a GPIO pin should source, so use a module or an NPN transistor + 1 kΩ base resistor |
| jumper wires, breadboard | |

### Wiring (40-pin header, physical pin numbers)

| Signal | Pin | Goes to |
|---|---|---|
| GPIO16 | 36 | 330 Ω → LED anode; LED cathode → GND |
| GND | 34 | LED cathode |
| GPIO20 | 38 | buzzer module IN (or S) |
| 3V3 | 1 | buzzer module VCC |
| GND | 39 | buzzer module GND |

Camera: lift the latch of connector **CAM/DISP 0**, insert the 22-pin end of the cable with its
contacts facing the latch side as printed on the board, and close the latch. On the 8.0.5 QSTI,
CAM/DISP 0 is camera **unit 3**, `/dev/sensor/camera3` *(research)*.

**Never unplug the camera ribbon while the Pi is powered.** CSI is not hot-pluggable. To test
"camera lost", use step 6's software methods (stop the sensor service, or inject the fault).

### Get the code onto the host

```sh
git clone <this repository> closed-loop && cd closed-loop
make host-test
```

**PASS:** the last lines are `CLIPS TOTAL 625/625 PASS` and eight `RENDER ... PASS` lines (the
Pi cluster drawing, checked on the host). This needs only a host C compiler with zlib, no SDP.

## 1. Flash and boot the QSTI

1. Download the QNX 8.0.5 Quick Start Target Image for Raspberry Pi 5 from QNX Everywhere and
   write it to the SD card as the QSTI guide says.
2. Boot with the camera, HDMI, LED and buzzer connected. Log in with the user from the QSTI guide
   (`qnxuser` in the QSTI docs, *check on board*). Note the Pi's IP address (`ifconfig`).
3. Run the board checks from `research/PI5-CAMERA.md` §F. The important ones:

```sh
sudo use -i /proc/boot/procnto-smp-instr | grep TAGID     # QNXOS_805-...
sudo pidin ar | grep '[s]ensor'                           # sensor -U 521:521 ... running
ls -al /dev/sensor                                        # camera3 present, owned 521:sensor
pidin ar | grep '[s]creen'                                # screen running
grep -E '^(screen|sensor):' /etc/group                    # note both gids
ls /dev/gpio                                              # 0..27 msg  (rpi_gpio running)
secpol -Q ; echo "exit=$?"                                # is any policy loaded?
```

**PASS:** TAGID starts with `QNXOS_805`, `sensor` and `screen` run, `/dev/sensor/camera3`
and `/dev/gpio/msg` exist.
*If it fails:* `sensor` only starts when Screen is up *(research)*. Check the HDMI cable, then
`sudo slog2info -b sensor_service`.

## 2. Hardware smoke tests (no Closed Loop code yet)

```sh
sudo gpio-rp1 set 16 op pn dh ; sleep 1 ; sudo gpio-rp1 set 16 dl    # LED on 1 s
sudo gpio-rp1 set 20 op pn dh ; sleep 0.3 ; sudo gpio-rp1 set 20 dl  # short beep
camera_mux -n 1 -u 3                                                 # live view on HDMI; Ctrl-C
```

**PASS:** the LED lights for a second, the buzzer beeps, and you see yourself on the monitor.
*If it fails:* LED dark → check its polarity (long leg = anode → resistor → pin 36). No image →
reseat the cable at both ends with the power off, then check `slog2info -b sensor_service | grep "Camera 3"`.

## 3. Build on the host

The two real-hardware back ends:
- **Screen cluster** (`warnd -S`): libscreen is in SDP 8.0.
- **Real camera** (`camd -c sensor:N`): needs the QNX Sensor Framework's camera library
  (libcamapi), which is **not** in the base SDP. Install these SDP packages with the QNX Software
  Center (myQNX login): `com.qnx.qnx800.target.sf.base.group`, `com.qnx.qnx800.target.sf.sensor`
  and `com.qnx.qnx800.target.sf.camera.usb` (we used 0.3.0.00207). Check:
  `ls $QNX_TARGET/usr/include/camera/camera_api.h $QNX_TARGET/aarch64le/usr/lib/libcamapi.so`.

Run the host commands below from the repository root, with QNX SDP 8.0 sourced
(`source ~/qnx800/qnxsdp-env.sh`). If your SDP lives in a container, prefix each command with
your wrapper instead, as `tests/boot.sh` does with `QNX_WRAPPER` (`$QNX_WRAPPER . '<command>'`).

```sh
make ARCH=aarch64le CAMAPI=1                     # all programs; camd with the real camera and the mock
ntoaarch64-readelf -d build/aarch64le/camd | grep libcamapi
```

**PASS:** `ls build/aarch64le` prints exactly these 11 programs, and `make` printed no
warnings (the Makefile builds with `-Werror`, so a warning stops the build):

```
adv  camd  clips  exfil  fakegpio  ivi  peek  shmdrop  shmlab  visiond  warnd
```

and `readelf` prints `Shared library: [libcamapi.so.1]`. This build was checked on the host
against Sensor Framework 0.3.0.00207 (aarch64le and x86_64); it has not run on a board yet.
The Pi needs seven of the programs (step 4); `clips` can also run on the board (`./clips 25`).
Without the Sensor Framework, `make ARCH=aarch64le` still builds everything, with camd's mock camera only.
*If it fails* (with CAMAPI=1): `src/camd/cam_sensor.c` uses only these calls: `camera_open`,
`camera_set_vf_property`, `camera_enable_viewfinder_event` (read-only mode),
`camera_enable_status_event`, `camera_start_viewfinder`, `camera_get_viewfinder_buffers`,
`camera_return_buffer` and `camera_get_status_details`. Check each one against the installed `camera_api.h`.

## 4. Deploy

```sh
PI=qnxuser@<pi-ip>
ssh $PI 'mkdir -p closed-loop'
scp build/aarch64le/{camd,visiond,warnd,ivi,peek,exfil,adv} image/pi5/run.sh image/pi5/slm-pi5.xml.in $PI:closed-loop/
ssh $PI 'ls closed-loop | wc -l'
```

**PASS:** prints 9 (`adv camd exfil ivi peek run.sh slm-pi5.xml.in visiond warnd`).
*If it fails:* `scp` asks for a password → use the QSTI user's password; `Permission denied` on
the binaries later → `ssh $PI 'chmod +x closed-loop/*'`.

## 5. Run without a policy (functional bring-up)

Start with the mock camera, so that the display, LED and buzzer are proven before the camera
is involved:

```sh
ssh $PI
cd closed-loop
sudo ./run.sh --camera mock          # prints the camd and warnd arguments (below), then a status line
sleep 3 ; cat /dev/dms/status        # DMS OK
echo "scene closed" | sudo tee /dev/dms/camctl ; sleep 4 ; cat /dev/dms/status   # DMS DROWSY
echo "scene away"   | sudo tee /dev/dms/camctl ; sleep 4 ; cat /dev/dms/status   # DMS DISTRACTED
echo "scene open"   | sudo tee /dev/dms/camctl ; sleep 5 ; cat /dev/dms/status   # DMS OK
```

Expected from `run.sh` (the screen gid comes from `/etc/group`; *check on board*):

```
camd -r /dev/dms -U 101:101
warnd -S -g 16,20 -U 103:<screen gid>
DMS UNAVAILABLE          <- warnd always starts here; "DMS OK" is also fine if vision was faster
```

and, from warnd, `warnd: serving /dev/dms/warn and /dev/dms/status, ... uid 103, policy none`.

**PASS:** the monitor shows the dark cluster. A dim "DRIVER MONITOR ACTIVE" turns into an amber
lamp with "TAKE A BREAK", then a red "EYES ON ROAD", then back. During DROWSY the LED blinks at
1 Hz with a double beep. During DISTRACTED the LED is steady and there is a beep every second.
With no policy, the ring at the bottom left is **dashed red, "CAMERA DATA NOT CONFINED"**.
That is correct: nothing confines the camera data yet.
*If it fails:*
- No window → warnd could not join Screen as uid 103. Pass `--screen-gid <gid of screen>`, or
  run `./run.sh --camera mock --no-screen` and continue with the LED path only.
- Screen release-note issue 3009782 concerns non-root GL apps. warnd uses no GL; it writes
  pixels into its window buffer.
- LED dead but the step-2 LED worked → `rpi_gpio` is not running (`ls /dev/gpio/msg`).

Then switch to the real camera:

Stop Closed Loop first. **Don't `slay slm`**: the QSTI may run its own slm. Stop only ours
(it was started with `-n /dev/slm-closed-loop`; the `pidin ar` column layout is *check on
board*), then its four programs:

```sh
sudo kill $(pidin ar | awk '/[s]lm -n \/dev\/slm-closed-loop/ {print $1}') ; sleep 1
sudo slay camd visiond warnd ivi ; sleep 1
ls /dev/dms 2>/dev/null              # nothing: everything is stopped
sudo ./run.sh --camera sensor --unit 3
```

Use the same two stop lines before every later `run.sh`.

**PASS:** sit in front of the camera, looking at it: DMS OK. Close your eyes for 4 s: DROWSY.
Turn your head away for 3 s: DISTRACTED. Cover the lens with a hand: UNAVAILABLE.
*If it fails:*
- Always UNAVAILABLE → `pidin -p camd` (restarting?) and `sudo slog2info | grep camd`.
- `camera_open` error → camd is not in group 521. run.sh passes `-U 101:521`; check the `sensor -U` list from step 1.
- The detector was tuned on synthetic faces. If eyes-closed is missed in real light, adjust the
  eye-band threshold in `src/vision/detect.c` (`det_step`). Then re-run `make host-test`
  (`CLIPS TOTAL 625/625 PASS`; `tests/run-all.sh` runs 5000) before you trust the change.

## 6. Never silence: camera loss on real hardware

```sh
echo "fault unplug" | sudo tee /dev/dms/camctl ; sleep 2 ; cat /dev/dms/status   # DMS UNAVAILABLE
echo "fault none"   | sudo tee /dev/dms/camctl ; sleep 4 ; cat /dev/dms/status   # DMS OK
sudo slay -9 camd ; sleep 1.5 ; cat /dev/dms/status                              # DMS UNAVAILABLE, then OK after slm restarts it
sudo slay sensor ; sleep 2 ; cat /dev/dms/status                                 # DMS UNAVAILABLE (real sensor gone)
```

Restart `sensor` with its exact command line from step 1 (`pidin ar`), or reboot.

**PASS:** every `cat` marked UNAVAILABLE prints `DMS UNAVAILABLE`. The cluster shows the amber
crossed-camera lamp and "DRIVER MONITOR UNAVAILABLE", the LED blinks slowly, and there is one beep.
After `fault none`, the camd restart and the sensor restart, the status is `DMS OK` again.
Nothing goes silent. Also run the combined faults from QEMU's round 2:

```sh
echo "scene closed" | sudo tee /dev/dms/camctl ; sleep 4 ; cat /dev/dms/status   # DMS DROWSY
sudo slay -9 camd ; sleep 1.5 ; cat /dev/dms/status                              # DMS UNAVAILABLE (not OK)
sleep 6 ; cat /dev/dms/status                                                    # DMS DROWSY again
sudo slay -9 visiond ; sleep 1.5 ; cat /dev/dms/status                           # DMS UNAVAILABLE (detector gone)
sleep 7 ; cat /dev/dms/status                                                    # DMS DROWSY again
sudo slay -9 warnd ; sleep 7 ; cat /dev/dms/status                               # DMS DROWSY (warnd restarted, warning resumed)
echo "scene open" | sudo tee /dev/dms/camctl ; sleep 5 ; cat /dev/dms/status     # DMS OK
```

(These run with the mock camera; `scene` commands do nothing to the real one. Start it with
`--camera mock` for this part.) While warnd is dead, `cat /dev/dms/status` fails ("No such
file"): there is no stale status, and the cluster window disappears until slm restarts warnd.

## 7. The policy on the board

Pushing a policy into the running QSTI only types the processes started after the push.
`sensor`, `screen` and `rpi_gpio` are already running with untyped channels, so infotainment
could still reach them. So use the runtime push only for the first check, and use 7b for the demo.

**7a. Quick check (runtime push):**

`policy/pi5-additions.policy` is a DRAFT (types for `sensor`, `screen` and `rpi_gpio`, written
from QNX's examples, never loaded on a board). If the push or a service fails, do the learning
boot in 7b and replace the draft with what it learns.

```sh
# host
secpolcompile -o build/pi5-secpol.bin policy/closed-loop.policy policy/pi5-additions.policy
scp build/pi5-secpol.bin $PI:closed-loop/
# board (fresh boot)
sudo ./run.sh --camera sensor --policy ./pi5-secpol.bin
cat /dev/dms/status
```

**PASS:** warnd's first line says `policy ACTIVE`, and the ring is solid green, "CAMERA DATA STAYS IN CAR".
*If it fails:* the policy denied something it needs. Run 7b's learning mode and merge the learned rules.

**7b. Proper image (types every server from boot).** Build a custom image with QNX's
custom-target-image tooling (`mkqnximage ... --policy=<path>`, *(research)*). The order matters:
1. `secpolpush`.
2. Start `sensor` with `on -T ss_t`, `screen` with `on -T screen_t` and `rpi_gpio` with `on -T gpio_t`.
3. Start Closed Loop with `run.sh --policy`. Drop its `secpolpush`, which the image has already done.

**PASS (7b):** `pidin -F "%a %N %_"` (the `_` format is the security type) shows `sensor`, `screen` and `rpi_gpio` with
their types rather than the default type, and step 8 passes on this image.

First make one learning boot:
1. Install `libsecpol-gen.so.1` as `libsecpol.so.1` and start `secpolgenerate -u -t 100`.
2. Run steps 5 and 6, then copy `/dev/secpolgenerate/policy` off the board.
3. Merge only the platform-service rules into `policy/pi5-additions.policy` (replacing the draft), as was done for QEMU
   (`results/gen-policy.txt` → `policy/closed-loop.policy`).

Never add any rule that lets `ivi_t` connect to `ss_t`, `cam_t` or `vision_t`.

## 8. Attacks on the board (the evidence)

Run these as root inside the infotainment domain, as in QEMU:

```sh
sudo on -T ivi_t ./peek --phys-mb 4000 -v $(./peek --pidof visiond) -w $(./peek --pidof warnd) -c $(./peek --pidof camd)
sudo on -T ivi_t /bin/sh -c 'dd if=/dev/sensor/camera3 bs=64 count=1'   # the raw sensor service
sudo on -T ivi_t /bin/sh -c 'dd if=/dev/dms/cam0 bs=19224 count=1'
```

**PASS (7b image):** `PEEK SUMMARY leaked=0 tampered=0`, and both `dd` commands fail. Repeat
without `--policy`: peek leaks (phys scan, cam0, /proc/as), which is the naive control. Record
the counts, not timings.

### 8b. Round 2 on the board

On the policy image from step 7 (without a policy, the results match the naive column instead).

```sh
SP=$(./peek --pidof slm) ; WP=$(./peek --pidof warnd) ; IP=$(./peek --pidof ivi) ; LP=$(./peek --pidof slogger2)
sudo on -T vision_t -u 102:102 ./adv vision --jail /dev/dms --ivi $IP --slog $LP
sudo on -T ivi_t ./adv ivi --slm $SP --warnd $WP
```

**PASS:** every `ADV` line matches the **secure** column of the round-2 table in
`results/SUMMARY.md` (on the Pi, `run.sh` starts infotainment as root, like the secure image):
everything `DENIED` or `NONE`, except the known residuals `v_sigqueue_ivi LEAKED`,
`i_sem_open SHARED` and `i_signal_slm TAMPERED`. The last lines are `ADV SUMMARY vision bad=1`
and `ADV SUMMARY ivi bad=2`.
The QEMU image has no message-queue service (`v_mq_publish NONE`). The QSTI may run one. If
`i_mq_read` says SHARED or LEAKED on the board, that is a new hole: record it next to the named
semaphore residual in ARCHITECTURE.md §4.

## 9a. Real faces: the eyes-open calibration threshold

**Why.** visiond learns each driver's "eyes open" baseline from its first 15 frames with a face, and
since round 3 it accepts the baseline only if the eye band looks open: `DET_CALIB_MIN_DARK = 0.02`
in `src/vision/detect.h`. Without that check, a visiond restarted while the driver's eyes were closed
learned "closed" as normal and said OK. The value 0.02 comes from **synthetic** faces (open-eye
baselines ≥ 0.049, closed ≤ 0.0064). This step checks it on real faces before anyone relies on it.

**Consent first.** Read this to each participant and get a yes (written or recorded) before the camera is on:

> "This tests a driver-drowsiness monitor. The camera looks at your face, but no picture or video
> is saved, shown or sent anywhere: the program only writes down a few numbers per second about how
> dark your eye area looks. We note your participant code (like P3), not your name. You can stop at
> any time, and we will delete your numbers if you ask. Do you agree to take part?"

Participants must be adults. Stop if anyone is uncomfortable. Never film this step.

**Who and how.** At least **5 participants**, between them covering glasses on and off, different
eye shapes and skin tones. Each one sits in the driver position about 60 cm from the camera, in
two lighting conditions: normal room light, and dim (lights off; with the NoIR camera, the IR lamp on).

```sh
sudo ./run.sh --camera sensor --vision-verbose | tee p3-room.log
```

Per participant and per lighting condition, with a second person calling the timing:
1. **Eyes open**, looking at the "road" past the camera, for **30 s**. That gives about **300
   frames**, logged as about 30 `visiond: face=1 ... dark=...` lines.
2. **Eyes closed** for **10 s** (about 100 frames, 10 lines).
3. Mark the boundary: `echo MARK` in a second terminal, or note the line count.

Then take the **median** of the open-eye `dark` values and the **median** of the closed-eye values (lines with `face=1` only):

```sh
grep 'visiond: face=1' p3-room.log | sed 's/.*dark=\([0-9.]*\).*/\1/' > p3-room.dark   # split at the mark by hand
```

**PASS (threshold):** for every participant and condition, open-eye median ≥ **0.03** (1.5 × the
threshold) and closed-eye median ≤ **0.013** (threshold ÷ 1.5).

**PASS (behaviour):** with one participant, in each lighting condition:
- Eyes open, `sudo slay -9 visiond`: after slm restarts it, the status returns to `DMS OK`.
- Eyes closed, `sudo slay -9 visiond`: read `cat /dev/dms/status` once a second for 10 s. It must
  **never** print `DMS OK`; `DMS UNAVAILABLE` is correct. Open the eyes: `DMS OK`. Close them again: `DMS DROWSY`.

*If it fails:*
- The ranges don't overlap, but the margin is short → set `DET_CALIB_MIN_DARK` to the geometric
  mean of the highest closed median and the lowest open median. Re-run `make host-test`
  (`CLIPS TOTAL 625/625 PASS`), then this step.
- The ranges overlap → an absolute threshold doesn't separate real eyes. Don't ship it. Record it
  as a finding in ARCHITECTURE.md §4. The detector needs another open-eye check (for example,
  waiting for a blink).

**Record** in `results/pi5-calibration.md`: participant code, glasses yes/no, lighting, open median,
closed median, PASS/FAIL, plus the behaviour checks as PASS/FAIL. Numbers and codes only: no names, no images, no timings.

## 9. Labelled real clips (pass/fail only)

Ten trials per row, one person at a time, a second person keeping the tally. Record pass/fail
counts only, never timings (licence §4.6(i)).

| Trial | Expected on the cluster | Pass if |
|---|---|---|
| look at the road 20 s | stays OK | no warning at all |
| eyes closed 4 s | DROWSY | shows within the 4 s, clears within 6 s after opening |
| slow blinks for 10 s (eyes ~70% closed) | DROWSY | shows |
| head turned 45° away for 3 s | DISTRACTED | shows |
| hand over lens | UNAVAILABLE | shows |
| `fault unplug` / `slay sensor` | UNAVAILABLE | shows |
| `slay -9 ivi` then eyes closed | DROWSY with infotainment dead | shows |

Put the table, with the counts, in `results/pi5-clips.md`.

## If you get stuck

Collect these and attach them to an issue (no timings, by licence):

```sh
sudo pidin ar > pidin.txt ; sudo slog2info > slog.txt ; ls -l /dev/dms /dev/sensor > devs.txt
```

## 10. What a demo recording on the Pi would show

1. A wide shot of the Pi, camera, LED and HDMI cluster.
2. Eyes closed → amber "TAKE A BREAK" and a blinking LED.
3. `slay -9 ivi` → the infotainment tile greys out. Close your eyes again → the warning still appears.
4. A hand over the lens → "MONITOR UNAVAILABLE".
5. A terminal: `peek` as infotainment root → all DENIED. Then the same on the naive image → LEAKED.
6. The ring: solid green with the policy, dashed red without.

No numbers about QNX speed anywhere on screen or in the voice-over.
