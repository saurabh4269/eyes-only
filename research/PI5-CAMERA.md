# Pi 5 + Camera Module 3 (IMX708) on QNX 8.0: frames, display, GPIO, secpol

Date accessed for every source: **2026-12-15**. "Verified" means I opened the page or file and read it. "UNVERIFIED" means it needs a check on the board (the exact commands are in §F).

## Summary (10 lines)

1. **Supported: yes.** The QNX 8.0.5 Quick Start Target Image (QSTI) for Pi 5 supports Camera Module 3 through the **QNX Sensor Framework**. Apps use the **Camera library (`libcamapi`, `<camera/camera_api.h>`, `LIBS += camapi`)**, not `libcapture` or V4L2.
2. **Service:** a single process, `sensor`, started at boot as `sensor -U 521:521 -b external -r /data/share/sensor -c /etc/config/sensor/sensor_rpi5.conf`. It starts as root and drops to uid/gid 521.
3. **Camera unit:** on the 8.0.5 QSTI, Camera Module 3 #1 on connector **DISP0** is **`SENSOR_UNIT_3`**, so open `CAMERA_UNIT_3`, path `/dev/sensor/camera3`. The default format is NV12 2304×1296 @ 30. A second module on DISP1 is unit 4. Units 1 and 2 are simulated colour bars and video playback.
4. **Device nodes:** `/dev/sensor/camera1..5` and `/dev/sensor/data1..2`, owned by `521:sensor`, mode `rw-rw----`. Clients must be in the sensor service's group.
5. **Who owns frames:** the `sensor` process owns the CSI-2/PiSP hardware, the IMX708 driver (`libimx708_external_camera.so`, loaded with dlopen) and `/dev/i2c6`. It hands buffers to client apps through libcamapi. **By default it also creates a Screen viewfinder window.** Set `CAMERA_IMGPROP_CREATEWINDOW = false` to keep frames out of Screen.
6. **QNX's own policy example** for the sensor service: `type ss_t; type ss_client_t; allow_attach ss_t /dev/sensor; allow ss_client_t ss_t : channel connect;`. On 8.0, launch with **`on -T ss_t`** (capital T; `-t` in 8.0 means tty).
7. **Minimal C sample** (event mode, pulse with a 5 s timeout, no Screen window) is in §B. It is adapted from QNX's GitLab samples `camera_example2_events` and `camera-dump-frame-no-screen`. The timeout doubles as the "camera failed / no frames" signal that ADDW §3.5 requires.
8. **Display:** Screen runs as `screen -c /usr/share/screen/graphics-rpi5-2xhdmi.conf` (micro-HDMI, default 1920×1080@60, set by `video-mode`). Users need to be in group `screen`. `fullscreen-winmgr` runs by default.
9. **GPIO:** two options. The `rpi_gpio` resource manager at `/dev/gpio/{0..27,msg}` (C helpers `rpi_gpio_setup()`/`rpi_gpio_output()` over `MsgSend`), or the BSP debug utility `gpio-rp1 set 16 op pn dh` / `gpio-rp1 set 16 dl`. On Pi 5 it is `gpio-rp1`, **not** `gpio-bcm2711`.
10. **Secpol:** QNX 8.0 supports security policies (`secpol`, `secpolcompile`, `secpolpush`, `secpolgenerate`, `on -T`), and Pi 5 BSP drivers link `libsecpol.so`. **I found no evidence the QSTI ships with a policy enforced (UNVERIFIED).** Check with `secpol -Q` and `ls /proc/boot/secpol.bin`. Enforcing one properly probably means building a custom image (CTI, `mkqnximage --policy=<path>`).

---

## A. Does the Pi 5 image support Camera Module 3, and through which API?

**Yes, on the QNX 8.0.5 QSTI, via the Sensor Framework and Camera library.**

- QSTI guide, "Next steps → Camera": https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.target_images/topic/qsti/next-steps.html
  - Hardware camera table: "Raspberry Pi Camera Module 3 | Raspberry Pi 5 ID: 3 (camera 1) 4 (camera 2) | Raspberry Pi 4 ID: 3"
  - "Raspberry Pi 5 cameras | **/etc/config/sensor/sensor_rpi5.conf** | **/etc/config/sensor/rpi5**" (default config, then reference configs)
  - Pi 5 units: "SENSOR_UNIT_1 - simulation; SENSOR_UNIT_2 - video playback; SENSOR_UNIT_3 - Pi camera module v3 #1; SENSOR_UNIT_4 - Pi camera module v3 #2; SENSOR_UNIT_5 - USB camera …; SENSOR_UNIT_6/7 - Intel D435 …"
  - "Currently, because recording and playback using the H.264 (AVC) and H.265 (HEVC) video compression standard is not supported, only uncompressed recording and playback is available."
  - Restart command given in the doc: `slay sensor` then `sensor -U 521:521 -r /data/share/sensor -b external -c /etc/config/sensor/sensor_rpi5.conf`. Test view: `camera_mux -n 1 -u 3`.
- QNX codelab "Run MediaPipe face detection from a QNX camera with Python" (Pi 5 + CM3 + QNX 8.0.5 QSTI): https://qnx.github.io/codelabs/mediapipe-camera-python/index.html
  - "The QNX Camera Library captures frames from the Raspberry Pi Camera Module 3. This codelab uses the camera's NV12 output …"
  - "The QNX Sensor Framework, which exposes the Raspberry Pi Camera Module 3 to the Camera Library through the image's `/etc/config/sensor/sensor_rpi5.conf` configuration."
  - "Connect Camera Module 3 to **DISP0** … select **camera unit 3**, as configured in the QNX 8.0.5 QSTI image. Camera unit numbers depend on the image and configuration; they are not physical connector numbers."
  - "Keep capture in the QNX Camera Library; OpenCV's `VideoCapture(0)` is not the camera path used by this target."
  - Example run output: "frame 0 faces=1 size=2304x1296" and "PROCESSED 60 frames in 2.4s = 25.1 FPS" (that was their MediaPipe pipeline. **Don't present it as our measurement, and see the licence note in §G.**)
- QNX codelab "Configure multiple camera sources on Raspberry Pi 5": https://qnx.github.io/codelabs/configure-multiple-camera-sources-on-RPI5/index.html
  - Requires the 8.0.5 QSTI: "Previous QSTI images, such as the image with QNX 8.0.4, are not compatible with this codelab".
  - Packages (re-install list): `qnx-rpi-camera-ipa qnx-sensor-framework qnx-sensor-framework-utils qnx-sensor-framework-example-configs qnx-sf-camera-imx708 qnx-sf-platform-broadcom-rpi5 qnx-screen qnx-egl qnx-gles …` (installed with `sudo apk add`).
  - Camera 3 = "Camera Module 3 connected to DISP0", camera 4 = "Camera Module 3 connected to DISP1".
- QNX blog (2026), "Refreshed QNX Quick Start…": https://qnx.software/en/blog/2026/refreshed-qnx-quick-start
  - "We added support for the Raspberry Pi Camera Module 3".
  - "uses the QNX Sensor Framework (an experimental version of which is also included in this month's release)". **The Sensor Framework in QNX Everywhere images is labelled experimental.**
- Porting guide: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/driver_Camera_sensor.html
  - "Linux has V4L2 (Video4Linux), while QNX has Sensor Framework." It also says the SF docs it links are **QNX SDP 7.1** docs: "certain terms may be outdated compared to SDP 8.0." There is no public 8.0 Sensor Framework or Camera library reference. The 8.0 URLs I tried (`/8.0/com.qnx.doc.camera/...`) return 404. **Use the 7.1 API reference**, e.g. https://www.qnx.com/developers/docs/7.1/com.qnx.doc.camera/topic/manual/use_camera_api.html

**Image version caveat.** An older codelab (https://qnx.github.io/codelabs/mediapipe-camera-sample/) used a different image layout: `sensor … -c /system/etc/config/sensor/sensor_demo.conf` (colour bars only). To get the real camera you had to restart with `/system/etc/config/sensor/camera_module3.conf`, where the IMX708 was **unit 1**. On 8.0.5 it is `/etc/config/sensor/sensor_rpi5.conf` with the IMX708 at **unit 3**. Run `pidin ar | grep sensor` on the board and read the `-c` file before hard-coding a unit.

### Boot sequence on the 8.0.5 image (from QNX's open-source image build)
Source: `targets/rpi5/snippets/post_start.~30.sensor_framework` in https://gitlab.com/qnx/custom-target-image-builds/repo (branch `release/CTI-8.0.5r1`), read via the GitLab API:
```sh
msix-rp1 --mode=config 11lll,13lll,47,48        # RP1 MSIX: I2C4, I2C6, MIPI0, MIPI1 interrupts
gpio-rp1 set 38 a3 pu ; gpio-rp1 set 39 a3 pu
/system/bin/i2c-dwc-rpi5 -p0x1f00088000 -c200000000 -q0xad --u6   # /dev/i2c6 = camera 1
gpio-rp1 set 40 a2 pu ; gpio-rp1 set 41 a2 pu
/system/bin/i2c-dwc-rpi5 -p0x1f00080000 -c200000000 -q0xab --u4   # /dev/i2c4 = camera 2
gpio-rp1 set 34 op dh pd ; gpio-rp1 set 46 op dh pd                 # "Enable CSI2 PiSP Frontend"
if [ -d /dev/screen ]; then
    # "There can only be 1 instance of sensor simultaneously."
    sensor -U 521:521 -b external -r /data/share/sensor -c /etc/config/sensor/sensor_rpi5.conf
    waitfor /dev/sensor/camera3
else
    echo '---> Error Screen not available.  Sensor framework will not be started.'
fi
```
Note that **the image only starts `sensor` when Screen is up**.

---

## B. Binaries, config files and a minimal C sample

### Service binary and options (7.1 reference; the 8.0 image uses the same flags)
https://www.qnx.com/developers/docs/7.1/com.qnx.doc.adas.system_services/topic/sensor_service.html
> Syntax: `sensor -c sensor_configuration_file | -d data_configuration_file -r rollpath -U uid:gid[,gidx] [-b board_name]`
> "-r rollpath: The directory where the Sensor service saves files that include images (from a camera) and data …"
> "-U uid:gid[,gidx]: … The user ID needs to be non-zero because the security protocol is to ensure you do not run as root."

Privacy note on `-r /data/share/sensor`: this is where the service writes recordings **if** a client calls the recording or encoding APIs. Closed Loop should never call `camera_start_video`, `camera_start_encode` or `camera_roll_*`. The 7.1 security page lists exactly which calls create files (§C).

### The Camera Module 3 config block (8.0.5 image), `/etc/config/sensor/sensor_rpi5.conf`
From `system/etc/config/rpi5/sensor/sensor_rpi5.conf` in the CTI repo above:
```
begin SENSOR_GLOBAL
    external_platform_library_path = libsensor_platform_broadcom_rpi5.so
    external_platform_library_variant = PLATFORM_VARIANT_BCM2712
end SENSOR_GLOBAL
...
# Camera Module 3 (camera 1)
begin SENSOR_UNIT_3
    type = external_camera
    name = imx708
    address = /usr/lib/libimx708_external_camera.so,1
    use_hardware_capture = true
    i2c_path = /dev/i2c6
    default_video_format = nv12
    default_video_resolution = 2304, 1296
    default_video_framerate = 30
    algorithm_config = /etc/config/sensor/rpi5/rpi5_algorithm_imx708.json, imx708
end SENSOR_UNIT_3
...
begin ISP_TUNING_1
    request_interim_data_unit = INTERIM_DATA_UNIT_1
    sensor_units = SENSOR_UNIT_3
end ISP_TUNING_1
```
Hardening idea: ship a cut-down config with only `SENSOR_UNIT_3` plus its ISP tuning and interim-data units. That removes the simulator, file and USB cameras, which shrinks the device surface.

### Ready-made test utilities on the image
- `camera_example3_viewfinder -u 3` (shows a viewfinder window) and `camera_mux -n 1 -u 3` (multiplexed view). Both are from the codelab and QSTI doc.
- Logs: `sudo slog2info -b sensor_service | grep "Camera 3"`. The codelab shows "Camera 3: rates 1, type 1, resolution 2304 x 1296".
- Image version: `sudo use -i /proc/boot/procnto-smp-instr` should show `TAGID=QNXOS_805-…`.

### Official C samples (QNX GitLab, QNX SDP 8.0)
- Event mode: https://gitlab.com/qnx/projects/camera-projects/applications/camera_example2_events (`camera_example2_events.c`)
- Callback mode, no Screen: https://gitlab.com/qnx/projects/camera-projects/applications/camera-dump-frame-no-screen. README: "QNX SDP 8.0 is required … Required package: com.qnx.qnx800.target.sf.base.group". `common.mk`: `LIBS += camapi`.
- Also in that group: `camera_example1_callback`, `camera_example3_viewfinder`, `camera-list`, `camera-manual-exposure`, `rpi-isp-tuning-example`.

API calls confirmed in those sources: `camera_open(unit, mode, &handle)`; `camera_get_vf_property(h, CAMERA_IMGPROP_FORMAT, &fmt)`; `camera_set_vf_property(h, CAMERA_IMGPROP_CREATEWINDOW, false)` (codelab); `camera_enable_viewfinder_event(h, CAMERA_EVENTMODE_READONLY, &key, &sigevent)`; `camera_enable_status_event(h, &key, &sigevent)`; `camera_start_viewfinder(h, vf_cb, status_cb, arg)`; `camera_get_viewfinder_buffers(h, key, &buf, NULL)`; `camera_return_buffer(h, &buf)`; `camera_get_status_details(h, pulse.value, &status, &extra)`; `camera_stop_viewfinder(h)`; `camera_disable_event(h, key)`; `camera_close(h)`; `camera_get_supported_cameras(n, &n, units)`. NV12 layout: `buf.framedesc.nv12.{width,height,stride,uv_offset,uv_stride}` with `buf.framebuf` as the base pointer (codelab). Status codes handled in example 2: `CAMERA_STATUS_CONNECTED`, `CAMERA_STATUS_VIEWFINDER_ACTIVE`, `CAMERA_STATUS_VIEWFINDER_ERROR`, `CAMERA_STATUS_FRAME_DROPPED`, `CAMERA_STATUS_USER_BUFFER_OVERFLOW`, `CAMERA_STATUS_VIDEOVF`.

### Minimal sample for Closed Loop (my synthesis of the two official samples; **not yet compiled**)
```c
/* closed_loop_cam.c  —  build: qcc -Vgcc_ntoaarch64le -o closed_loop_cam closed_loop_cam.c -lcamapi */
#include <camera/camera_api.h>
#include <sys/neutrino.h>
#include <sys/siginfo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>

#define PC_DATA   (_PULSE_CODE_MINAVAIL + 1)
#define PC_STATUS (_PULSE_CODE_MINAVAIL + 2)
#define FRAME_TIMEOUT_NS (500ULL * 1000000ULL)   /* no frame for 500 ms => "camera unavailable" warning */

static void process_nv12(const camera_buffer_t *b) {
    const uint8_t *y  = b->framebuf;                               /* Y plane  */
    const uint8_t *uv = b->framebuf + b->framedesc.nv12.uv_offset;  /* UV plane */
    (void)uv;
    /* run the attention model on y[] (stride = b->framedesc.nv12.stride) here.
       Emit ONLY a verdict (e.g. ATTENTIVE/DISTRACTED). Never copy, store or send pixels. */
    (void)y;
}

int main(int argc, char **argv) {
    camera_unit_t unit = (argc > 1) ? (camera_unit_t)atoi(argv[1]) : CAMERA_UNIT_3; /* 8.0.5 QSTI: CM3 on DISP0 */
    camera_handle_t h = CAMERA_HANDLE_INVALID;
    camera_eventkey_t dkey, skey;
    struct sigevent dev, sev;
    struct _pulse p;
    camera_error_t e;

    e = camera_open(unit, CAMERA_MODE_DREAD | CAMERA_MODE_PREAD | CAMERA_MODE_PWRITE, &h);
    if (e != CAMERA_EOK) { fprintf(stderr, "camera_open: %d\n", e); return 1; }

    /* Keep frames out of Screen: the Sensor service creates a viewfinder window by default. */
    camera_set_vf_property(h, CAMERA_IMGPROP_CREATEWINDOW, 0);

    camera_frametype_t ft;
    camera_get_vf_property(h, CAMERA_IMGPROP_FORMAT, &ft);
    if (ft != CAMERA_FRAMETYPE_NV12) fprintf(stderr, "warning: frametype %d, expected NV12\n", (int)ft);

    int chid = ChannelCreate(_NTO_CHF_PRIVATE);
    int coid = ConnectAttach(0, 0, chid, _NTO_SIDE_CHANNEL, 0);
    SIGEV_PULSE_INIT(&dev, coid, -1, PC_DATA, NULL);
    SIGEV_PULSE_INIT(&sev, coid, -1, PC_STATUS, NULL);
    camera_enable_viewfinder_event(h, CAMERA_EVENTMODE_READONLY, &dkey, &dev);
    camera_enable_status_event(h, &skey, &sev);

    e = camera_start_viewfinder(h, NULL, NULL, NULL);   /* event mode: no callbacks */
    if (e != CAMERA_EOK) { fprintf(stderr, "start_viewfinder: %d\n", e); camera_close(h); return 1; }

    for (;;) {
        uint64_t to = FRAME_TIMEOUT_NS;
        TimerTimeout(CLOCK_MONOTONIC, _NTO_TIMEOUT_RECEIVE, NULL, &to, NULL);
        if (MsgReceivePulse(chid, &p, sizeof p, NULL) == -1) {
            if (errno == ETIMEDOUT) { /* raise DMS FAILURE WARNING (cf. 2023/2590 §3.5) */ continue; }
            break;
        }
        if (p.code == PC_DATA) {
            camera_buffer_t b;
            if (camera_get_viewfinder_buffers(h, dkey, &b, NULL) == CAMERA_EOK) {
                process_nv12(&b);
                camera_return_buffer(h, &b);          /* must always return the buffer */
            }
        } else if (p.code == PC_STATUS) {
            camera_devstatus_t st; uint16_t extra;
            camera_get_status_details(h, p.value, &st, &extra);
            if (st == CAMERA_STATUS_VIEWFINDER_ERROR) { /* raise failure warning */ }
        }
    }
    camera_stop_viewfinder(h);
    camera_disable_event(h, dkey); camera_disable_event(h, skey);
    camera_close(h);
    return 0;
}
```
Notes:
- Example 2 uses `MsgReceivePulse` with a 5000 ms `TimerTimeout`. The 500 ms here is my choice.
- The return-code semantics (`-1`/`errno` vs `EOK`) follow standard QNX `MsgReceivePulse`. Example 2 checks `err != EOK` and then reads `errno`.
- Before trusting the sample, check the exact `camera_eventkey_t` type name and the varargs form of `camera_set_vf_property` against `<camera/camera_api.h>` in the installed SDP (`com.qnx.qnx800.target.sf.base.group`). The codelab passes `false`.

---

## C. Device paths and who owns frames (input for the security policy)

**Paths, verified in the codelab output on the 8.0.5 QSTI:**
```
$ ls -al /dev/sensor
-rw-rw----  1 521 sensor 0 ... camera1
...                            camera5
-rw-rw----  1 521 sensor 0 ... data1
-rw-rw----  1 521 sensor 0 ... data2
$ sudo pidin ar | grep sensor
  913444 sensor -U 521:521 -b external -r /data/share/sensor -c /etc/config/sensor/sensor_rpi5.conf
```
Other nodes the camera path depends on: `/dev/i2c6` (camera 1) and `/dev/i2c4` (camera 2), served by `i2c-dwc-rpi5`; `msix-rp1` for RP1 interrupts; and `/dev/screen`.

**Who owns frames:** the **`sensor` process** (Sensor service). It loads `libsensor_platform_broadcom_rpi5.so` (CSI-2/PiSP) and `libimx708_external_camera.so`. QNX docs say: "The QNX Sensor Service uses dlopen() to load the external camera driver at runtime" (https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/driver_Camera_example.html). From the 7.1 Camera library overview (https://www.qnx.com/developers/docs/7.1/com.qnx.doc.camera/topic/manual/camera_arch_functions.html): the Sensor service "processes requests from applications that use the Camera library API" and "handles the main interactions" with the "Screen service, and managing a viewfinder window and Stream object of the image buffers from a camera". From the 7.1 Image Buffer Access page (https://www.qnx.com/developers/docs/7.1/com.qnx.doc.camera/topic/manual/camera_buffers.html):
> "After this function succeeds, a viewfinder window is created for you by default."
> "Event mode gives you read/write access to buffers and allows you to define your own threading model."
> "The Sensor service won't hold more than CAMERA_IMGPROP_NUMUSERBUFFERS buffers for the application …"

So in a Closed Loop policy the processes that can touch pixels are: **`sensor`**, **our inference client** (libcamapi links into it), and **`screen` if a viewfinder window or stream exists**. Turn the window off with `CAMERA_IMGPROP_CREATEWINDOW=false`, and keep any HDMI UI free of pixels (verdict and status only).

**Group rule.** 7.1 security page (https://www.qnx.com/developers/docs/7.1/com.qnx.doc.adas.system_services/topic/sensor_security.html):
> "The Sensor service must be started as root, but it drops privilege to a non-root user after initialization completes. Client processes must be a member of the same group as the Sensor service to successfully connect. The -U 521:521 option should be given on the command line to specify the runtime user:group."

QNX's no-Screen sample README adds a group for the login user: `sensor -U 521:521,1000 -b external -r /data/share/sensor -c …`. Policy idea: run the inference process in group 521 and leave every other process out of it. Don't add 1000.

**MAC policy example from QNX (7.1 doc, same page):**
```
type ss_t;
type ss_client_t;
allow_attach ss_t /dev/sensor;
allow ss_client_t ss_t : channel connect;
```
Their startup line is `on -t ss_t sensor -U521:521 -r … -c …`. **On QNX 8.0 the type flag is `-T`**: per the 8.0 `on` page (https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/o/on.html), "-T type: Runs the command as a given type after looking up the policy for the type in the security policy file", and `-t tty` is something else. In 8.0 that line becomes `on -T ss_t sensor …`.

Procmgr abilities the Sensor service needs (same 7.1 page): `PROCMGR_AID_PATHSPACE, MEM_PEER, MEM_SPECIAL, MEM_PHYS, MEM_LOCK, SETUID, SPAWN, FORK, PROT_EXEC, KEYDATA, PRIORITY, INTERRUPT`.

Calls that create files (so Closed Loop must never call them): Camera library `camera_roll_get_path/set_path`, `camera_roll_open_video/close_video`, `camera_set_filename`, `camera_start_encode/stop_encode`, `camera_start_video/stop_video`, `camera_roll_set_filename_suffix`; Sensor library `sensor_roll_*`, `sensor_start_recording/stop_recording`.

**UNVERIFIED:** how buffers reach the client (shared memory mapped from `sensor`, Screen buffers, or a copy), and whether `sensor` still allocates Screen buffers when `CREATEWINDOW=false`. Run the checks in §F and use `secpolgenerate` to observe the real connections.

---

## D. HDMI display (Screen) and GPIO (LED/buzzer) on Pi 5

### Screen
- QSTI "Next steps → Display resolution" (link above): "By default, Screen uses the configuration file at **/usr/share/screen/graphics-rpi5-2xhdmi.conf** (on both the Raspberry Pi 4 and 5) and requires a configuration file as the first argument to run the Screen binary." Edit `begin winmgr → begin display 1 → video-mode = 1920 x 1080 @ 60`, then reboot. "Run `drm-detect-displays` to view a list of resolutions." "If you create a new user … and you want to use any graphical output, you must add that user to the user group `screen` by editing `/etc/group`."
- Pi 5 BSP Screen release notes: https://www.qnx.com/developers/docs/BSP8.0/com.qnx.doc.bsp.releasenotes/topic/rel_gfx.sdp80.PUA2025-010.bsp.broadcom.rpi5.bcm2712.html
  - Display interface: micro-HDMI. Configs shipped: `graphics-rpi5-2xhdmi.conf`, `graphics-rpi5-hdmi1.conf`, `graphics-rpi5-hdmi2.conf`, `graphics-rpi5-virtual.conf` (under `/usr/lib/graphics/drm-rpi5/` in a BSP build). Start command: `screen -c /usr/lib/graphics/drm-rpi5/graphics-rpi5-2xhdmi.conf; waitfor /dev/screen` with `LD_LIBRARY_PATH` including `/usr/lib/graphics/drm-rpi5`.
  - Known issue 3009782: "Running OpenGL/Vulkan applications as a non-root user while Screen and drm-rpi5 are run as root results in an (expected) permission denied error, but also crashes the application." **Relevant if the UI runs as a non-root user.**
  - Known issue 3005307: the Screen security-policy docs mention `/dev/drm/...`, which "does not apply for the Rpi5. Workaround: For Rpi5, use /dev/dri/...". **Relevant when writing Screen policy rules.**
- `fullscreen-winmgr` runs by default and forces apps fullscreen. The multi-camera codelab stops it (`sudo slay fullscreen-winmgr`) before `camera_mux`.

### GPIO for LED / buzzer
Option 1: **`rpi_gpio` resource manager** (in the Pi 5 image; the CTI installs it via `targets/rpi5/snippets/system_files.custom.rpi_gpio` → `bin/rpi_gpio`).
- QSTI doc "QNX OS on the Raspberry Pi → Resource managers": https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.target_images/topic/qsti/qnxos_on_rpi.html
  > "The `rpi_gpio` resource manager registers the path **/dev/gpio** … creates a file for each GPIO pin, with a name matching that of the GPIO number, along with a single **msg** file" → `ls /dev/gpio` gives `0 … 27 msg`. "You can read and write the numbered files … you can use shell utilities such as `echo` and `cat` on these files." "You can use the **msg** file to send ad-hoc messages …"
  - The doc's `pidin` example shows Pi 4 hardware (Cortex-A72, `devb-sdmmc-bcm2711`), so check that the same applies on Pi 5 (§F).
  - **UNVERIFIED:** the exact text values the numbered files accept for `echo` (e.g. `echo 1 > /dev/gpio/16`, or whether a direction must be set first). Use the C API below, which is verified source.
- Official C helper (QNX GitLab, `hardware-component-samples`): https://gitlab.com/qnx/projects/hardware-component-samples. Files: `common/rpi_gpio/rpi_gpio.c`, `common/rpi_gpio/public/rpi_gpio.h`, `common/system/gpio/sys/rpi_gpio.h`, sample `led-blink/c/src/led-blink.c`. It opens `/dev/gpio/msg` and uses `MsgSend` with `rpi_gpio_msg_t` (`hdr.mgrid = RPI_GPIO_IOMGR`, subtypes `RPI_GPIO_SET_SELECT`, `RPI_GPIO_WRITE`, `RPI_GPIO_READ`, `RPI_GPIO_ADD_EVENT`, `RPI_GPIO_PWM_SETUP`, `RPI_GPIO_PWM_DUTY`, `RPI_GPIO_PUD`). The LED sample:
  ```c
  #include "rpi_gpio.h"
  rpi_gpio_setup(GPIO16, GPIO_OUT);      // LED on GPIO16 (header pin 36), GND on pin 14
  rpi_gpio_output(GPIO16, GPIO_HIGH);    // on
  rpi_gpio_output(GPIO16, GPIO_LOW);     // off
  ```
  For a buzzer, an active buzzer on a second pin works the same way. A passive buzzer needs PWM: the header defines `RPI_GPIO_PWM_SETUP` and `RPI_GPIO_PWM_DUTY`, but PWM on Pi 5 is **UNVERIFIED**.
- Python module `rpi_gpio` (like RPi.GPIO) is also on the image: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.interfacing/topic/rpi/rpi_GPIO-apis.html

Option 2: **`gpio-rp1`** (Pi 5 BSP utility). On Pi 5 it replaces `gpio-bcm2711`, which is Pi 4 only.
- https://www.qnx.com/developers/docs/BSP8.0/com.qnx.doc.bsp_raspberrypi.bcm2712.rpi5_8.0/topic/gpio-rp1.html
  > Syntax `gpio-rp1 get|set|funcs [gpio number] [set options]`; set options `ip op a0-a5 pu pd pn dh dl`.
  > Examples: "gpio-rp1 set 20 op pn dh — Set GPIO20 to output with no pull and driving high"; "gpio-rp1 set 20 dl — Set GPIO20 to output low/zero (must already be set as an output)".
  > Warning: "The "set" command writes directly to the GPIO control registers, ignoring whatever else maybe using them (such as device drivers). It is designed as a debug tool, use at your own risk!"
  - For the demo: `gpio-rp1 set 16 op pn dh` (LED on) and `gpio-rp1 set 16 dl` (off). For the product, use `rpi_gpio` so only one process owns the GPIO registers, which is also the cleaner policy story.
  - Don't touch GPIOs 32, 34, 38–41 and 46. The image uses them for Ethernet reset, camera I²C and CSI enable (they are RP1-internal, not header pins; see the boot snippet in §A).

---

## E. Is secpol supported on the Pi 5 image?

- **The OS supports it:** QNX 8.0 ships `secpol`, `secpolcompile`, `secpolgenerate`, `secpollaunch`, `secpolmonitor`, `secpolpush` and `on -T` (8.0 utilities index). From the `secpol` page (https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/s/secpol.html):
  > "Without a policy in effect, all type identifiers are zero and processes with the PATHSPACE procmgr ability can attach channels anywhere in the path space. With the policy in effect, processes can only attach in a limited set of locations. Pushing the security policy (using secpolpush) triggers policy enforcement. It should be one of the first things that you do when you startup your system."
  > "-Q Queries the current policy identifier … If a policy has been pushed to procmgr, the id of the policy can be queried. If the id has the most significant bit set, the policy is immutable."
  > The compiled policy "must be located at /proc/boot/secpol.bin".
  > "Start up resource managers after your push the policy."
- **Pi 5 BSP binaries are secpol-aware:** the BSP Driver Commands page lists `libsecpol.so` as a required library for the I²C, SPI, serial, USB and network drivers (https://www.qnx.com/developers/docs/BSP8.0/com.qnx.doc.bsp_raspberrypi.bcm2712.rpi5_8.0/topic/driver_commands.html). That shows the binaries can run under a policy, not that one is loaded.
- **Image tooling can add one:** `mkqnximage … [--policy=none|path]` (https://www.qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/m/mkqnximage.html). Its `ifs_start` snippets cover "security policy loading if appropriate". The QSTI and CTI are built with mkqnximage (https://gitlab.com/qnx/custom-target-image-builds/repo, `mkqnximage/README.md`).
- **Is a policy enforced on the stock QSTI? UNVERIFIED, probably not.** In the CTI repo (`release/CTI-8.0.5r1`) I found no `.pol` file or `secpolpush` call. The only file with "secpol" in its name, `mkqnximage/rpi5/rpi/snippets/secpolgen.type_rpi5`, just mounts `/boot` and runs `/boot/onboot`. I did not read every build diff in full.
- **Practical consequence (my inference from the doc text above):** policy enforcement should start before resource managers start. Pushing a policy on an already-booted QSTI would leave existing servers attached with type 0. For a credible demo, build a CTI with `--policy=<our.pol>` (or an `ifs_start` snippet that pushes the policy early), and start `sensor`, the inference client and the UI with `on -T <type>`. A runtime-only push is fine for experiments, but say so in the demo.

---

## F. Exact checks to run on the board

```sh
# 0. Image version (codelab): expect TAGID=QNXOS_805-...
sudo use -i /proc/boot/procnto-smp-instr | grep TAGID

# 1. Camera stack present and which config/unit is live
sudo pidin ar | grep '[s]ensor'                 # note the -c file and -U uid:gid list
ls -l /etc/config/sensor/sensor_rpi5.conf /etc/config/sensor/rpi5/
waitfor /dev/sensor/camera3 10 && ls -al /dev/sensor
sudo slog2info -b sensor_service | grep -E "Camera 3|Camera 4"
camera_mux -n 1 -u 3                            # visual check (needs Screen); Ctrl-C to stop
apk info 2>/dev/null | grep -E "sensor|sf-|camera"   # installed SF packages
ls /usr/include/camera/camera_api.h 2>/dev/null; ls /usr/lib/libcamapi* /lib/libcamapi* 2>/dev/null

# 2. Who talks to whom (for the policy) — run our client, then:
pidin -p closed_loop_cam fd                     # connections the client holds (expect sensor, maybe screen)
pidin -p sensor fd                              # sensor's connections (i2c, screen, msix-rp1 ...)
pidin -p closed_loop_cam mem | grep -iE "shmem|sensor|screen"   # how frame buffers are mapped
ls -l /dev/shmem
id                                              # is our user in group 521 / 'sensor'?
grep -E "^sensor|^screen" /etc/group

# 3. Does CREATEWINDOW=false really keep frames out of Screen?
#    Run client with and without the property; compare:
pidin -p screen fd ; pidin -p closed_loop_cam fd

# 4. Secpol status
secpol -Q ; echo "exit=$?"                      # policy id if one is pushed
ls -l /proc/boot/secpol.bin
which secpol secpolpush secpolcompile secpolgenerate secpolmonitor on
pidin ar | grep -i secpol

# 5. GPIO
pidin -p rpi_gpio ; ls /dev/gpio
gpio-rp1 get 16
gpio-rp1 set 16 op pn dh ; sleep 1 ; gpio-rp1 set 16 dl     # LED on GPIO16 / pin 36
echo 1 > /dev/gpio/16 ; cat /dev/gpio/16                    # test text interface (syntax UNVERIFIED)

# 6. Display
pidin ar | grep '[s]creen'                      # which graphics*.conf is in use
drm-detect-displays
```

---

## G. Notes and caveats for the team

- **Licence.** Per our project memory, QNX bans publishing QNX timing or QNX-vs-Linux benchmarks. The codelab's "25.1 FPS" is QNX's own published figure. Don't publish our own QNX FPS or latency numbers, and don't compare with Linux. Functional claims (frames never leave, failure warning fires) are fine.
- The Sensor Framework in QNX Everywhere images is called **experimental** in QNX's own blog. Expect rough edges, and keep a fallback demo using camera unit 1 (simulator colour bars) in case the CSI ribbon or driver fails on the day.
- There is no public SDP 8.0 Camera or Sensor API reference. The 7.1 reference plus the 8.0 GitLab samples are the best sources. Check every API name against the installed header.

## Source index (all opened 2026-12-15)
- QSTI Next steps: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.target_images/topic/qsti/next-steps.html
- QSTI QNX OS on the Pi: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.target_images/topic/qsti/qnxos_on_rpi.html
- Codelab, multi-camera Pi 5: https://qnx.github.io/codelabs/configure-multiple-camera-sources-on-RPI5/index.html
- Codelab, MediaPipe Python (Pi 5, 8.0.5): https://qnx.github.io/codelabs/mediapipe-camera-python/index.html
- Codelab, MediaPipe C++ sample (older image layout): https://qnx.github.io/codelabs/mediapipe-camera-sample/
- CTI build repo (8.0.5): https://gitlab.com/qnx/custom-target-image-builds/repo (branch `release/CTI-8.0.5r1`)
- Camera samples: https://gitlab.com/qnx/projects/camera-projects/applications (camera_example2_events, camera-dump-frame-no-screen)
- GPIO samples: https://gitlab.com/qnx/projects/hardware-component-samples
- Sensor service (7.1): https://www.qnx.com/developers/docs/7.1/com.qnx.doc.adas.system_services/topic/sensor_service.html
- Sensor security (7.1): https://www.qnx.com/developers/docs/7.1/com.qnx.doc.adas.system_services/topic/sensor_security.html
- Camera lib overview / buffers / event mode / callback mode (7.1): https://www.qnx.com/developers/docs/7.1/com.qnx.doc.camera/topic/manual/camera_arch_functions.html , …/camera_buffers.html , …/camera_event_mode.html , …/camera_callback_mode.html
- Porting guide, SF note: https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.qpg/topic/driver_Camera_sensor.html
- Pi 5 BSP: gpio-rp1 https://www.qnx.com/developers/docs/BSP8.0/com.qnx.doc.bsp_raspberrypi.bcm2712.rpi5_8.0/topic/gpio-rp1.html ; driver commands …/driver_commands.html ; Screen release notes https://www.qnx.com/developers/docs/BSP8.0/com.qnx.doc.bsp.releasenotes/topic/rel_gfx.sdp80.PUA2025-010.bsp.broadcom.rpi5.bcm2712.html
- UART page (shows `gpio-rp1`, `msix-rp1` usage on Pi 5): https://www.qnx.com/developers/docs/qnxeverywhere/com.qnx.doc.interfacing/topic/rpi/rpi_GPIO_UART.html
- 8.0 utilities: secpol https://qnx.com/developers/docs/8.0/com.qnx.doc.neutrino.utilities/topic/s/secpol.html ; on …/o/on.html ; mkqnximage …/m/mkqnximage.html
- QNX blog, refreshed QSTI: https://qnx.software/en/blog/2026/refreshed-qnx-quick-start
