# Eyes Only (film v2): audit

Film: `film/v2/eyes-only.mp4` (render r4, built by `tools/build.py` and rendered on a burst Azure VM). r4 fixes one
accuracy point in r2 (see "r4 accuracy fix" below).
Paths below are relative to `projects/closed-loop/`.

## Technical

| | value | how measured |
|---|---|---|
| Duration | 103.73 s | ffprobe |
| Video | H.264 1920×1080, 30 fps, yuv420p | ffprobe |
| Audio | AAC, −14.0 LUFS integrated, LRA 7.2 LU, true peak −1.4 dBFS | ffmpeg ebur128 (two-pass loudnorm in build.py) |
| Black frames / silence over 1 s | none | `qc_teaser` (qc/) |
| Contact sheet | `eyes-only-contact.jpg` (one frame every 3 s), checked by eye | |

## First 10 seconds (the hook)

From `build/timeline.md`:

| t (s) | picture | sound |
|---|---|---|
| 0.00 | Cluster: MONITOR ACTIVE, music app playing "Night Drive" | radio host: "Evening, night owls. This one's for everyone still dri—" |
| 3.11 | infotainment killed mid-word: tile goes Offline | tape-stop, the radio dies |
| 4.35 | DROWSY lights up while infotainment is still dead ("Music died. Warning didn't.") | warnd buzzer |
| 6.69 | slm restarts infotainment ("Music's back.") | radio returns |
| 6.74–9.67 | | host: "[clears throat] Sorry about that. Lost you for a sec." |
| 10.00 | cut to the tour replay | |

The product (the warning surviving an infotainment crash) and the button-up line both land before 10 s.
build.py asserts the v02 line ends by 10.05 s.

## Every claim and number → source

| # | on screen / spoken | source | text in file |
|---|---|---|---|
| 1 | "Since July twenty twenty-six, every new car in the EU must catch you looking away"; chip "EU 2019/2144 · ADDW / Every new car from 7 July 2026" | README.md:43-44; research/SOURCES.md:61-67 | "Every new car registered in the EU from 7 July 2026 must have an advanced driver distraction warning (Regulation (EU) 2019/2144 …)". The line runs over the EYES ON ROAD state, the distraction warning. |
| 2 | "Reuters, twenty twenty-three: carmaker staff sharing clips from customers' cars"; chip "Reuters · 6 Apr 2023" | research/SOURCES.md:12 | Reuters, "Tesla workers shared sensitive images recorded by customer cars", 6 Apr 2023. The film says "car cameras", never "cabin camera". |
| 3 | "7 attacks from infotainment root" (UI pane) | ui/v2/cluster.js routes (7 keys) | |
| 4 | "Leaks 7"; "Seven tries. Seven times, it got in." | results/SUMMARY.md:11 (infotainment attacks leaked = 7); results/naive-console.log:150,152,171,176,177,178,185 | Seven LEAKED results. Six read frame bytes; `setuid_vision` says "became uid 102 and opened visiond memory" (the memory that holds the frame) without reading one (src/attack/peek.c:240). So the counter says "Leaks", not "Frames leaked", and the line says "got in", not "got your face". |
| 5 | MONITOR UNAVAILABLE after the no-policy attacks ("Root also killed the detector") | results/naive-console.log:187 | `SHELL kill_visiond TAMPERED` |
| 6 | ASCII face, "160x120" in the terminal | results/naive-console.log:152 (terminal text = lines 147-169, verbatim) | The face is the mock camera's synthetic face. |
| 7 | "Leaks 0"; "Root got zero frames."; "Zero." | results/SUMMARY.md:12 | secure: leaked 0 |
| 8 | "Twenty times, no."; 20 DENIED lines | results/SUMMARY.md:12,15; results/secure-console.log:148-180 (verbatim) | refused = 20; `sed -n 148,180p … \| grep -c DENIED` = 20 |
| 9 | "Operation not permitted" | results/secure-console.log:153 | `ATTACK cam_open DENIED open(/dev/dms/cam0): Operation not permitted` |
| 10 | "From outside the camera, four words are all anyone can read. Okay. Drowsy. Distracted. Unavailable."; /dev/dms/status chips | src/common/dms.h:33-36; film/CORRECTION.md | `"OK"`, `"DROWSY"`, `"DISTRACTED"`, `"UNAVAILABLE"` |
| 11 | Cold open: killed, warning while dead, restarted | results/secure-console.log:64,67,76 | `TEST ivi_killed PASS` · `TEST new_warning_while_ivi_dead PASS (DMS DROWSY)` · `TEST ivi_restarted_by_slm PASS` |
| 12 | "Can't see you? It says so." (lens covered → UNAVAILABLE) | results/secure-console.log:108 | `TEST lens_covered_unavailable PASS (DMS UNAVAILABLE)` |
| 13 | "Even with the camera and the radio both down" (combined still) | results/SUMMARY.md:62 | `camd_dead_while_ivi_dead PASS` |
| 14 | "QNX 8.0 · QEMU · simulated camera & infotainment" (UI header) | ui/v2/index.html:17 | |
| 15 | "Same programs. Same attacks. One change: the QNX security policy is on." | results/SUMMARY.md:7,11-12 | naive and secure both run infotainment as root, same binaries; only the policy differs. |

No other numbers are spoken or shown. There are no QNX timing or performance figures and no QNX-vs-Linux
comparison (licence). Log addresses and pids appear only inside the verbatim log lines. Track titles
("Night Drive", "Highway Song") are the guest's own strings from `ui/v2/recording.js`.

## Real

- The cluster footage is the real `ui/v2` replaying the bundled recording (`ui/v2/recording.js`, last
  regenerated at 1175d8a, the same commit as the current `results/`; counts match SUMMARY.md). It was captured
  headless with `shared/video/capture` (Playwright virtual clock, deterministic frames).
- Terminal shots (S11, S13) are verbatim log excerpts (`film/v2/terminal/*.txt`, cut with `sed`, not edited).
- Buzzer sounds are re-created from warnd's own on/off pattern (`film/audio/buzzer-*.wav`).

## Simulated

- QNX 8.0 runs in QEMU x86_64. Mock camera with a synthetic face. Infotainment is a stand-in program that
  plays no audio. The cluster is drawn on the host from warnd's serial output.

## Dramatised or edited

- **Radio:** the music and the radio host are sound design, cut at the real infotainment kill and brought back
  at the real slm restart. The kill is the harness's deliberate `kill -9` (a crash test).
- **Pacing:** replay holds are editorial. The cold open's first frame is held about 3 s and S09's first
  frame about 5 s under the narration; 1.4 s with no visible change is dropped from S12. The `?play=tour` replay (calm → drowsy →
  distracted → calm) holds 2.5 s on each state change so it lands on the narration. Terminal lines are
  revealed at reading pace. The S14–S16 stills are the UI's own `?scene=` states, held under the VO.
- **Run order:** the recording's policy-on run comes first. The film shows the no-policy run first. Both are
  separate real runs; nothing is spliced inside a run.
- **Overlays:** the rail chips (ADDW, Reuters, "Same car · same programs / Security policy off") and the
  `/dev/dms/status` word chips are film overlays.
- **Voice:** a synthesized narration voice (ElevenLabs eleven_v3, library voice "Leo Ashcraft – Late-Night
  Radio"), atempo 1.06. v14 has "Twenty tries." cut out (see transcript-check.md). v09 was re-voiced for r4
  (below).
  Music and SFX are generated with ElevenLabs. This is disclosed in UPLOAD.md only, not in the film.

## Not in the film (disclosed in UPLOAD.md)

- Two covert channels between a compromised detector and cooperating compromised infotainment (named
  semaphores, SIGCONT values; ARCHITECTURE.md §4). Infotainment on its own, even as root, got no frame.
- In the secure image, root infotainment can still signal slm. The prod image (uid 200) refuses that.

## r4 accuracy fix

r2 said "Seven tries. Seven times, it got your face" over a counter labelled "Frames leaked 7". Only 6 of the 7
LEAKED results read a frame; the 7th (`setuid_vision`) opened visiond's memory. r4:
- ui/v2 and the film's shell page label the counter **Leaks** (7 is exact for that label). The README alt text
  and ui/v2/CAPTURE.md say the same.
- v09 is re-voiced as **"Seven tries. Seven times, it got in."** Same voice (Leo Ashcraft, `oJUpLOe3yEYTEIjO6ddh`),
  eleven_v3, stability 0.5, similarity 0.8, style 0, speed 1.1, seed 11, generated in a short take right after
  v08 so the delivery follows on (`voice/take-v09b`; only its v09 is used). It is 1.36 s shorter, so everything
  after S10 moves 1.36 s earlier; nothing else changed. The old line needed a head trim; the new one does not.
- All ui/v2 frames were recaptured (`tools/capture.sh all`, headless) and the film re-rendered on burst.

## Changes outside film/v2

- `ui/v2/cluster.js` (committed in a244430, film-capture only):
  1. `?scene=X&enter=1` plays the UI's own entrance animations on a still.
  2. `?play=tour` replays calm → drowsy → distracted → back on road from the recording, with 2.5 s holds.
  Default behaviour is unchanged when these parameters are absent.

## Checks

- [x] Every VO clip transcribes back (0 of 19 flagged); the final mix transcribes to the full script (transcript-check.md).
- [x] 20 DENIED lines in terminal/secure.txt.
- [x] No duration or timing figure appears in any frame.
- [x] "From outside the camera, four words …" wording per CORRECTION.md; no "cabin camera", "compliant", "certified".
- [ ] `github.com/saurabh4269/eyes-only` must be public before upload (shown on the end card).
- [ ] **Not yet listened to end to end by a human.**
