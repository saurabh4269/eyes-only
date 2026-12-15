# Closed Loop: demo film plan

> **This is the plan, written before recording.** The film as made is described in
> [film/README.md](../film/README.md): about 2 minutes, QEMU and the simulated camera only (no
> hardware, no real face), AI narration. It predates the round-2 tests; see
> [film/CORRECTION.md](../film/CORRECTION.md). The Pi column of the shot list is not filmed.

Story brief, beat script and shot list, written before anything was recorded, so the
recording serves the story and not the other way round.

Every claim below is checked against the code, `results/SUMMARY.md` or
`research/SOURCES.md`. Lines that must not change wording without re-checking are
marked ✓src.

## Story brief

**What it really does (one line).** A driver-monitoring camera on QNX 8.0. The camera frames
stay inside two jailed processes; the rest of the car, root in infotainment included, gets
four words (OK / DROWSY / DISTRACTED / UNAVAILABLE); the warning still reaches the driver
when infotainment is dead, and loss of the camera is announced, never silent.

### The six answers
1. **Whose moment?** A driver late on a long drive home, eyes getting heavy. Grateful
   something is watching out for them, and uneasy about what else that something can see.
2. **Why do today's options fail them?** The camera that keeps you awake points at your face
   for the whole drive. It has to run on a computer that also runs apps, updates and a
   connection, so the warning and the footage both depend on everything else working and
   behaving. Car-camera recordings have already left cars: Reuters (6 Apr 2023) on recordings
   from customers' car cameras shared among Tesla employees ✓src; a 2025 breach of a dashcam
   company's video store that included inward-facing cabin clips ✓src.
3. **The reframing insight.** The law already says the footage must stay *within the closed-loop
   system* and never be available to third parties (Reg. (EU) 2019/2144, Art. 6(3)) ✓src.
   Closed Loop takes that literally: **the camera can warn you, but four words are all that
   ever leave it.**
4. **What makes it real?** Real runs, not mock-ups: the same binaries booted twice, once
   without the policy and once with it. In the naive run, infotainment root draws the
   driver's face out of the camera on its own terminal (`results/naive-console.log`, the ASCII
   face after `ATTACK cam_open LEAKED`). With the policy, the same attacks from infotainment
   root are refused (0 leaked, 0 tampered: `results/SUMMARY.md`). The EU date: all new
   registrations need ADDW from **7 July 2026** ✓src. The warnd buzzer's own double beep.
5. **The one strong example, start to finish.** One drive: eyes close → amber DROWSY and the
   buzzer → infotainment is killed (`kill -9`), its tile greys out → eyes close again → the
   warning still appears → an attacker with root in infotainment tries for the face → refused,
   ring stays solid green → hand over the lens → MONITOR UNAVAILABLE, never silence → eyes
   open, back to calm.
6. **How does the person end?** Eyes open, the cluster calm and green, the ring lit. Closing
   line: *"It watches the road with you. It doesn't watch you for anyone else."*

### Choices
- **Hook shape:** a sourced date over a lived moment. The film opens inside the night drive
  with one fact (from July 2026, every new car in the EU is watching its driver). The twist
  (what root in the head unit can do with that camera) is held for the middle third.
- **Register and music:** tense alertness, calm surface. Night-drive pulse, low, no drops.
  Silence under the face reveal.
- **Voice:** low, calm, measured, a little close to the mic, as if talking to the driver at
  night. Not a hype voice: the product's whole personality is "calm, one warning at a time".
- **Narration share:** the cluster and the buzzer carry the warning beats; narration fills the
  gaps. The terminal carries the twist (the face appearing line by line), with no voice over it.
- **Tech in the story?** Only one piece, because it *is* the insight: the QNX security policy
  is the difference between the two runs. Named once ("the same code, without the policy"),
  never listed. Microkernel, secpol types, chroot jail, slm go in the write-up.
- **Nearest reference:** the Aevy short (start inside the moment; one insight changes how you
  see it; the tech is the reason the insight works), with the Maga lesson of one strong
  example seen through to its payoff.
- **Real-world footage needed:** a driver's eyes in a parked car at night, dashboard light
  only (staged, disclosed); on hardware, the Pi 5 + Camera Module 3 + HDMI cluster on the dash.
- **Length:** planned at 90 s; the film as made runs about 2 minutes.

## Beat script

Time codes are targets. "Cluster" means the cluster UI (`host/cluster.html` via `host/mirror.py`
in QEMU; warnd's own Screen window on the Pi HDMI).

| # | Time | Beat | Line (voice, or *caption*) | Picture | Sound |
|---|---|---|---|---|---|
| 1 | 0–8 | Moment | "Late. Long road. Your eyes are getting heavy." | Driver's eyes in dashboard light (staged), cut to the cluster, calm: green eye, DRIVER MONITOR ACTIVE | Road hum, slow pulse |
| 2 | 8–16 | The fact | "From July 2026, every new car sold in Europe has to watch for this, with a camera on your face, the whole drive." ✓src | Cluster, the four tell-tales dim across the top; slow push in | Pulse |
| 3 | 16–24 | Example, part 1 | (no voice) | Eyes close → amber DROWSY card, coffee cup | warnd double beep (real) |
| 4 | 24–34 | The failure | "That camera is there to keep you awake. But it lives on the same computer as the apps. And when that crashes…" | Infotainment tile, ALIVE, music playing → `kill -9 ivi` → tile greys, chip **INFOTAINMENT: DEAD** | Music cuts dead |
| 5 | 34–40 | Example, part 2 | "…the warning has to come anyway." | Eyes close again → amber DROWSY with *shown with infotainment stopped* (`cluster-secure-drowsy-ivi-dead.png`) | Double beep |
| 6 | 40–48 | Turn | "Now ask the other question. If someone gets root in that infotainment, what can they see?" | Terminal opens over the dead tile; prompt as infotainment root | Pulse drops out |
| 7 | 48–60 | The twist | *the same code, no security policy* (caption only) | Naive run: `peek` as infotainment root; `ATTACK cam_open LEAKED`; the driver's face draws itself in ASCII, line by line; hold on it | **Silence**, then one low note |
| 8 | 60–72 | The insight | "The law already says this footage has to stay inside a closed loop. So we made the loop real. With the QNX policy, four words leave the camera. OK. Drowsy. Distracted. Unavailable." ✓src | Secure run: the same `peek`, every line DENIED; cut to the ring turning solid green, *camera data stays in car* (`cluster-secure-end.png` vs `cluster-naive-end.png`) | Pulse returns |
| 9 | 72–80 | Never silent | "And if it can't see you, it says so." | Hand over the lens → crossed camera, MONITOR UNAVAILABLE (`cluster-secure-unavailable.png`) | Single beep |
| 10 | 80–90 | Payoff | "It watches the road with you. It doesn't watch you for anyone else." *Closed Loop · QNX 8.0* | Hand away, eyes open, cluster back to green; ring lit; driver's eyes on the road | Pulse resolves, road hum |

Notes on truth:
- Beat 2: ADDW applies to all new registrations of M and N vehicles from 7 Jul 2026 (new types
  from 7 Jul 2024). "Every new car sold in Europe" = EU new registrations; say "Europe" only
  because the regulation is EU-wide. Don't say "the law requires a camera": DDAW/ADDW can be
  met other ways; "has to watch for this" is the claim, the camera is the usual way. If in
  doubt, use the caption *EU Regulation 2019/2144 · ADDW · all new cars from 7 July 2026*.
- Beat 4: "lives on the same computer as the apps" describes this prototype's single-board
  setup (Pi 5 runs both), which is also the point: separation comes from the OS, not from a
  second box. Do not claim any named car maker shares a computer this way.
- Beat 8: "four words leave the camera" is exact for an honest vision process. Of the routes a
  compromised one could use, the 9 core exfil routes are refused (0 of 9), but round 2 found two
  covert channels to cooperating infotainment code (film/CORRECTION.md has the corrected line). The film never
  claims a compromised detector *plus* compromised infotainment root is contained; that
  residual is in ARCHITECTURE.md §4 and the write-up.
- No speed or timing numbers on screen or in the voice. The naive `peek` prints
  `ATTACK cam_control TAMPERED froze the camera feed for 0.3 s`: **crop or cut that line**,
  and never show run-qemu's "finished after N s" line.

## Shot list

Record these on purpose, each as its own clip. "Now" = possible today in QEMU; "Pi" = after
HARDWARE-BRINGUP.md steps 1–7.

| Shot | For beat | Now (QEMU) | Pi (hardware) |
|---|---|---|---|
| S1 Driver's eyes, dashboard light | 1, 3, 5, 10 | Phone video in a parked car at night: eyes open, slow blink, eyes closing, hand over the camera, eyes open. 4 takes | Same, with the Pi camera on the dash in frame |
| S2 Cluster calm | 1, 2, 10 | `python3 host/mirror.py --replay results/secure-events.jsonl`, record the browser at the boot_attentive moment, 1280×720 | HDMI screen filmed head-on, warnd window, LED dark |
| S3 DROWSY | 3 | Replay, seek to `eyes_closed_drowsy` | Real eyes closed in front of Camera Module 3; LED blinking, buzzer audible |
| S4 Infotainment killed | 4 | Replay, seek to `kill -9 infotainment`; tile greys, chip turns DEAD | Terminal: `slay -9 ivi`, then the screen |
| S5 DROWSY with infotainment dead | 5 | Replay at `new_warning_while_ivi_dead` (= `cluster-secure-drowsy-ivi-dead.png`) | Real eyes closed again while ivi is down |
| S6 Terminal, naive, face appears | 7 | Re-type nothing: play the `ATTACK` block of `results/naive-console.log` (`grep -n '^ATTACK'`) into a dark terminal at reading pace (a small `cat` with per-line delay), font large. Show the `ATTACK cam_open LEAKED` line, then the face | Same command on a naive Pi image (step 8 of bring-up), real camera: the face is the presenter's |
| S7 Terminal, secure, all DENIED | 8 | Same from `results/secure-console.log`: the `ATTACK … DENIED` block and `PEEK SUMMARY leaked=0 tampered=0` | Same on the Pi with the policy pushed at boot |
| S8 Rings side by side | 8 | `cluster-naive-end.png` → `cluster-secure-end.png`, cross-fade on the ring area only | The two Pi runs |
| S9 Lens covered | 9 | Replay at `lens_covered_unavailable` (= `cluster-secure-unavailable.png`) | Hand over the real lens; LED slow blink, one beep |
| S10 Hardware wide | 10 | — (end on S2 + S1) | Pi, camera, LED and HDMI cluster on the dash, one slow pan |

Audio to capture: the warnd buzzer patterns (DROWSY double beep, UNAVAILABLE single beep) on
the Pi; in QEMU, synthesise the same patterns from `src/warn/out_gpio.c` and disclose it.

## Disclosures (upload text and AUDIT.md, never in the film)
- Driver close-ups are staged in a parked car.
- QEMU version: cluster footage is a replay of a real recorded run (`results/secure-events.jsonl`),
  the mock camera stands in for Camera Module 3, terminal output is replayed from the real logs
  at reading pace, and the beeps are re-created from warnd's patterns.
- The naive image is the same binaries with no security policy loaded, built for comparison.
- Voice and music: state whether AI-generated.
- Residual risk (in the write-up): with infotainment running as root, a compromised detector
  plus cooperating infotainment-root code could still publish a frame through named shared
  memory, by deleting camd's shm guard first; see ARCHITECTURE.md §4.

## Stranger test (fill after the cut)
- Problem felt within ~10 s?
- One repeatable line? (target: "It can warn you. Four words are all that leave it.")
- One example seen through to the payoff?
- Is the ASCII face still a surprise when it lands?
- Not yet listened to by a human:
