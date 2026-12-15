# Eyes Only: upload text (YouTube + Devpost)

Film: `film/v2/eyes-only.mp4` (1920×1080, 30 fps, H.264 + AAC 48 kHz, about 1:45, −14 LUFS).
Captions: `film/v2/eyes-only.srt` (the narration, timed to the film; upload it as English subtitles).
Thumbnails (no text in them): `shared/branding/eyes-only/thumb-16x9.png` for YouTube (1280×720),
`shared/branding/eyes-only/thumb-3x2.png` for Devpost (1500×1000). `alternate.png` is the spare.

Before publishing: make `github.com/saurabh4269/eyes-only` public (the end card shows that URL).

---

## YouTube

**Title** (68 characters)

```
Eyes Only: the car camera that can warn you but can't spy (QNX 8.0)
```

**Description**

```
A driver-monitoring camera has to watch your face for the whole drive. In a real car it shares a computer with the music player, the apps and the internet. Eyes Only keeps the camera's frames inside two jailed QNX processes: from outside the camera, the only thing anyone can read is one of four words (OK, DROWSY, DISTRACTED, UNAVAILABLE). The warning still reaches the driver when infotainment is dead, and losing the camera is announced, never silent.

What you see:
0:00 The music app is killed mid-song. The drowsiness warning still lights up, and the music comes back.
0:41 No security policy: infotainment root reads the camera (all 7 of its attacks leak) and draws the driver's face in its terminal.
1:05 Same programs, same root, same attacks, QNX security policy on: 0 frames, 20 refusals.
1:21 Four words are all that can be read from outside the camera, and the cluster still warns when the camera and infotainment are both down.

Code, tests and write-up: https://github.com/saurabh4269/eyes-only

How this film was made (please read):
- Everything on the dashboard is the project's own cluster UI replaying events recorded from QNX 8.0 runs in QEMU x86_64. The camera is simulated (a mock camera that draws a synthetic face; no real person was filmed), infotainment is a small stand-in program, and the cluster is drawn on the host from the lines warnd writes to the guest's serial port.
- The replays are paced for viewing: holds were added between real events so each change lands on its line, and one 1.4-second stretch with no visible change was dropped. Event order inside each run is the recording's. The run without a policy and the run with it are two separate boots of the same binaries.
- The terminal shots are verbatim lines from the committed console logs (results/naive-console.log, results/secure-console.log), revealed at reading pace.
- The "radio" is sound design: the stand-in infotainment program plays no audio. The music and the host's voice cut out on the real kill event and come back on the real restart.
- The narration voice is synthesized (ElevenLabs), as are the music and sound effects. The warning buzzer is re-created from warnd's own on/off pattern.
- Not shown in the film: two covert channels stay open between a compromised detector and compromised infotainment working together (named semaphores, SIGCONT signal values; ARCHITECTURE.md section 4). Infotainment on its own, even as root, got no frame.
- The film makes no performance claims and shows no timing figures.
```

**Tags**

```
QNX, QNX 8.0, driver monitoring, DMS, automotive security, privacy, embedded, microkernel, secpol, infotainment, hackathon
```

**Subtitles:** upload `eyes-only.srt` as English.

---

## Devpost

**Project name:** `Eyes Only`

**Tagline** (≤ 200 characters)

```
A driver-monitoring camera on QNX 8.0 that can warn you but can't spy on you: from outside the camera, four words are all anyone can read.
```

**Video:** the YouTube link above. **Thumbnail / gallery image:** `thumb-3x2.png`.

**Try it out:** `https://github.com/saurabh4269/eyes-only` (`tests/run-all.sh` reproduces every count).

**Built with:** `qnx-8.0`, `qnx-secpol`, `slm`, `c`, `qemu`, `python`, `javascript`

**Inspiration**

```
From 7 July 2026 every new car registered in the EU must warn a distracted driver, which in practice means a camera on your face for the whole drive. That camera usually shares a computer with infotainment: apps, updates and a network connection. Car-camera footage has escaped before (Reuters, 6 Apr 2023). We wanted a camera that keeps you awake without being able to tell on you.
```

**What it does**

```
Three small programs (camera, detector, warning owner) run beside a stand-in infotainment program on QNX 8.0. The detector raises DROWSY or DISTRACTED; warnd drives the cluster, an LED and a buzzer by itself. Infotainment, even running as root, can read one line: OK, DROWSY, DISTRACTED or UNAVAILABLE. If infotainment crashes, the warning still comes. If the camera is covered, unplugged or crashes, the cluster says so.

In the recorded runs: without the policy, infotainment root leaked frames in 7 of 7 frame-read attacks. With the policy, 0 leaked and 20 attempts were refused (results/SUMMARY.md).
```

**How we built it**

```
All the confinement is QNX secpol plus the microkernel's message passing: typed channels (only the detector may connect to the camera), our own permission classes checked on every open, type transitions after start-up, chroot jails into /dev/dms, and slm to start everything and restart whatever dies. Three QEMU images run the same binaries: no policy, policy with infotainment as root, and policy with infotainment as an ordinary user.
```

**Challenges, accomplishments, what we learned, what's next:** copy the matching sections of
`WRITEUP.md` (the round-2 covert-channel findings and the Raspberry Pi 5 bring-up stay as written there).

**Disclosures** (paste at the end of the Devpost story):

```
Recorded in QEMU x86_64 with a simulated camera (synthetic face) and a stand-in infotainment program; the Raspberry Pi 5 build compiles but has not run on the board. The demo film replays those recordings at viewing pace; its narration voice, music and sound effects are synthesized, and the car-radio audio is sound design synced to the real infotainment kill and restart. Two covert channels remain between a compromised detector and compromised infotainment (ARCHITECTURE.md section 4).
```
