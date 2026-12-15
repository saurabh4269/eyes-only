# Eyes Only: film v2 shooting script

- **Character:** "The Late Shift" host, a late-night FM radio host keeping a lone driver company.
  Low, close, unhurried and dryly amused. He's part of the car's radio, so when infotainment dies, he
  dies with it (see VOICE.md).
- **Length:** 1:55 (115 s), 1920×1080, 30 fps.
- **Music bed:** original "Night Drive" cue. Slow warm synth pads and a soft late-FM pulse around
  72 BPM, a muted Rhodes, no drums until the flip (S12), then a light brushed pulse. It plays **as
  the radio** (diegetic: radio EQ, slight mono) in S01 and S04, and **as score** (wide, clean) from S05.
  It drops out completely in S02, S11 and the first half of S10.
- **VO word count:** 226 words over 115 s overall (about 2.0 words/s). Inside the speaking windows (about 90 s)
  it's **2.5 words/s**, right at the ceiling, so keep the read unhurried and let silences, not speed, set the pace. Roughly 26 s of the film has no voice (cold-open kill and warning, tile flips,
  the face, the end-card tail).
- **Captions:** none burned in over the cluster; the UI's own headline under the bezel is the
  caption (ui/v2/CAPTURE.md: "omit any extra caption overlay"). Ship an SRT of the VO for YouTube.
- **Audio tags:** ElevenLabs v3. Five tags across 18 lines ([clears throat], [sighs], [whispers],
  [laughs softly], [softly]), plus one written "uh" and written pauses ("…").

## Pre-flight (production agent, once)

Run from the workspace root `qnx-global/` unless noted. Frames go under `projects/closed-loop/film/v2/frames/`
(don't commit them).

```sh
# 0. Optional: re-sync the UI's bundled recording with the committed results. The bundled excerpt is
#    from a7442e9; results/ were re-run since (1175d8a), with the same counts in SUMMARY.md.
#    This rewrites ui/v2/recording.js, so it's a code-side change; skip it if code is frozen and
#    note it in AUDIT.
(cd projects/closed-loop && python3 ui/v2/capture.py --refresh)

# 1. Terminal excerpts, verbatim log lines (no edits, no trimmed figures):
mkdir -p projects/closed-loop/film/v2/terminal
sed -n 147,169p projects/closed-loop/results/naive-console.log  > projects/closed-loop/film/v2/terminal/naive.txt   # 23 lines: header → face
sed -n 148,180p projects/closed-loop/results/secure-console.log > projects/closed-loop/film/v2/terminal/secure.txt  # 33 lines: 20 DENIED
# check: naive.txt line 6 is "ATTACK cam_open … LEAKED …160x120…", last line is the face's bottom border;
#        grep -cE '^(ATTACK|SHELL) +\S+ +DENIED' secure.txt  →  20
```

Shorthand used below: `CAP` means
`node shared/video/capture/capture.mjs --root projects/closed-loop/ui/v2 --page index.html`.
That's Playwright on a virtual clock, so `?play=` holds (`cluster.js:220-241`) are frame-exact.

| Capture | Command | Virtual timeline (from `cluster.js` holds) |
|---|---|---|
| **A** kill | `CAP --query "play=kill" --duration 12.5 --out projects/closed-loop/film/v2/frames/A-kill` | 0–1.8 "Music on. Monitor on." (Night Drive) · 1.8 ivi killed: shutter, Offline, "Music died." · 4.6 DROWSY amber, "Music died. Warning didn't." · 8.8 "Music's back." (Highway Song) · 9.25 MONITOR ACTIVE, "The monitor never stopped." |
| **B** naive | `CAP --query "play=naive" --duration 11.5 --out …/frames/B-naive` | 0–1.8 policy **off**, MONITOR ACTIVE · 1.8 audit pane "7 attacks from infotainment root" · 2.95 first tile · 8.39 7th LEAKED, counter 7 · ≈9.4 MONITOR UNAVAILABLE ("Root also killed the detector") · ≈10.4 end |
| **C** secure | `CAP --query "play=secure" --duration 11.5 --out …/frames/C-secure` | 0–1.8 policy **on** · 2.95 first tile BLOCKED · 8.39 last tile · ≈10.4 "Root got zero frames." (8.9–10.3 shows no visible change, so the edit drops it) |
| **D** stills | `CAP --query "scene=<name>" --frames 1 --out …/frames/D-<name>` for `before calm drowsy distracted unavailable combined` | static holds; `seek()` (`cluster.js:198-218`) throws if the recording isn't in the expected state |
| **T** terminal | Remotion `<RootShell>` component reading `film/v2/terminal/{naive,secure}.txt` (LOOK.md §4). Fallback: `node shared/video/capture/capture.mjs --root projects/closed-loop/film --page terminal.html --query "src=v2/terminal/naive.txt&n=<K>" --frames 1` per line K (old styling, see CAPTURE GAP) | line reveal at film pace |

---

### S01 · 0:00.0–0:04.6 (4.6 s) · COLD OPEN: on air
**Screen:** ui/v2 cluster. Left: MONITOR ACTIVE / All good, neutral silver light, "Security policy
on". Right: Now playing **Night Drive**, moon cover. Under the bezel: "Music on. Monitor on. / Two
separate programs."
**Capture:** A. Hold frame 0 for 2.8 s, then play virtual 0.0→1.8.
**VO** (starts 0:00.5, radio-EQ'd, as if from the car speakers): "Evening, night owls. This one's
for everyone still out driv—"
**On-screen text:** UI only.
**SFX · Music:** "Night Drive" as radio, mid-song, low tyre hiss under it. The VO is **cut dead at
exactly 0:04.6, mid-word**, on the frame where the media panel starts its collapse.

### S02 · 0:04.6–0:07.4 (2.8 s) · COLD OPEN: the radio dies
**Screen:** Infotainment collapses to a line (`@keyframes cut` + `fall` shutter), then **Offline /
Infotainment stopped**. Left pane still reads MONITOR ACTIVE. Caption: "Music died. / The monitor
keeps watching."
**Capture:** A, virtual 1.8→4.6.
**VO:** none.
**On-screen text:** UI only.
**SFX · Music:** a short tape-stop plus a dry relay click at 0:04.6, then **music and voice gone**.
Only tyre hiss and a faint engine drone. Let the silence sit.

### S03 · 0:07.4–0:11.6 (4.2 s) · COLD OPEN: the warning didn't
**Screen:** The road lights amber (`illuminate`). Coffee-cup icon, **DROWSY / Take a break**. Right
pane still Offline. Caption: **"Music died. Warning didn't."** / "Infotainment is dead. The warning
still came."
**Capture:** A, virtual 4.6→8.8.
**VO:** none. The product says it.
**On-screen text:** UI only.
**SFX · Music:** `film/audio/buzzer-drowsy.wav` (warnd's real on/off pattern), starting on the amber
frame, −12 dB under 0 VO level, high-passed slightly so it reads as a dashboard and not a smoke alarm.

### S04 · 0:11.6–0:15.0 (3.4 s) · COLD OPEN: the radio's back
**Screen:** Infotainment fades back in, Now playing **Highway Song**. "Music's back. / The monitor
never stopped." At 9.25 virtual the monitor returns to MONITOR ACTIVE.
**Capture:** A, virtual 8.8→12.2.
**VO** (0:12.0, radio EQ for the first two words, then opening to full-range close-mic as he "steps
out" of the radio): "[clears throat] Sorry about that. We, uh, lost you for a second."
**On-screen text:** UI only.
**SFX · Music:** the buzzer stops on the OK frame. The radio bed fades back in **mid-phrase** (as if
it had kept playing somewhere), then crossfades from radio-EQ to full-range score by 0:15.

### S05 · 0:15.0–0:22.5 (7.5 s) · THE MOMENT
**Screen:** ui/v2 `drowsy`: amber DROWSY, coffee cup, Highway Song playing. "Eyes closing. Take a
break."
**Capture:** D-drowsy.
**VO:** "The radio died. The warning didn't. It's late, the road's long, and your eyes are doing the
slow-blink thing."
**On-screen text:** UI only.
**SFX · Music:** score low, a single soft buzzer-drowsy cycle under "slow-blink" (at −20 dB).

### S06 · 0:22.5–0:31.0 (8.5 s) · WHY IT MATTERS
**Screen:** ui/v2 `calm`: MONITOR ACTIVE, neutral light. "Watching. Not recording. / Infotainment only
ever sees one word."
**Capture:** D-calm.
**VO:** "Since July twenty twenty-six, every new car registered in the EU has to catch that. So: a
camera. On your face. All night."
**On-screen text:** lower-third (LOOK.md §3, rail style), 0:23.0–0:27.0: `EU 2019/2144 · ADDW · new
registrations from 7 July 2026`.
**SFX · Music:** score continues, pads open slightly on "All night."

### S07 · 0:31.0–0:39.0 (8.0 s) · WHY TODAY FAILS
**Screen:** ui/v2 `distracted`: red EYES ON ROAD / Look ahead. "Eyes off the road."
**Capture:** D-distracted.
**VO:** "And car cameras? [sighs] Not famous for keeping secrets. In 2023, Reuters reported carmaker
staff passing round clips from customers' car cameras."
**On-screen text:** lower-third 0:34.0–0:38.5: `Reuters · 6 Apr 2023`.
**SFX · Music:** score thins to pads only. Don't play the distracted buzzer here; it would fight the line.

### S08 · 0:39.0–0:44.5 (5.5 s) · THE SETUP
**Screen:** ui/v2 `before`: Music on. Monitor on. Night Drive. "Two separate programs."
**Capture:** D-before.
**VO:** "And this camera shares a computer with your music. And the apps. And the internet."
**On-screen text:** UI only.
**SFX · Music:** pads hold one chord, slowly filtering down.

### S09 · 0:44.5–0:51.0 (6.5 s) · THE QUESTION
**Screen:** The same cluster, now from the run with **no policy**: rail reads **Security policy off**
(red shield-off). MONITOR ACTIVE.
**Capture:** B. Hold frame 0 for 4.7 s, then play virtual 0→1.8. The audit pane opens on the cut to S10.
**VO:** "Late-night question. No security policy, and somebody gets root on the music player. [beat]
What can they see?"
**On-screen text:** UI only.
**SFX · Music:** the bed drops to one sustained low note and a slow heartbeat-tempo pulse.

### S10 · 0:51.0–1:00.5 (9.5 s) · THE TWIST
**Screen:** The infotainment pane becomes the audit: "7 attacks from infotainment root". Tiles flip
red **LEAKED** one by one, and the **Leaks** counter climbs to **7** (0:57.6). The monitor
drops to amber **MONITOR UNAVAILABLE** (0:58.6). Caption: **"Root saw the driver." / "No policy. Root
also killed the detector."**
**Capture:** B, virtual 1.8→11.3.
**VO** (0:54.0): "Oh. [beat] Oh, that's… not great."
**VO** (0:58.0, after the counter lands): "Seven tries. Seven times, it got in."
**On-screen text:** UI only.
**SFX · Music:** a dry, low tick on each LEAKED tile (seven ticks, synced to the frames where
`data-result` turns `leaked`). A sub-drop on the counter's 7. The low note stops at 0:58.6.

### S11 · 1:00.5–1:08.0 (7.5 s) · THE FACE
**Transition in:** the ui/v2 power-off collapse (`cut` + `fall`, LOOK.md §5) on the infotainment
pane, opening into root's terminal.
**Screen:** `<RootShell>` (LOOK.md §4): rail "INFOTAINMENT · ROOT SHELL", shield-off "Security policy
off". `naive.txt` lines 1–6 at 0.25 s/line (the last of them is `ATTACK cam_open LEAKED read a
160x120 frame of the driver from /dev/dms/cam0`), a 0.8 s hold, then the 17 face rows at
0.12 s/row. **Hold on the finished face** to 1:08.0.
**Capture:** T (naive.txt, all 23 lines).
**VO** (1:03.5) [whispers]: "That's you."
**VO** (1:05.8, normal voice, deadpan): "…Not your best angle."
**On-screen text:** the log lines themselves.
**SFX · Music:** near silence, a faint CRT/coil hum, one soft keyclick per header line, nothing on the
face rows. No music.

### S12 · 1:08.0–1:19.0 (11.0 s) · THE FLIP
**Screen:** Back on the cluster, same moment, run **with the policy**: rail **Security policy on**
(shield-check). The tiles flip green **BLOCKED** and the counter stays **0**. Caption: "Root tries
the camera." → **"Root got zero frames." / "Same attacks. Policy on."** (lands at 1:17.0).
**Capture:** C, virtual 0→8.9, then 10.3→11.9 (the dropped 1.4 s has no visible change).
**VO** (1:08.3): "Same programs. Same root. Same attacks. One difference: the QNX security policy is
on."
**VO** (1:17.3): "Zero."
**On-screen text:** UI only.
**SFX · Music:** the score returns warm with the brushed pulse entering. A soft, bright tick on each
BLOCKED tile (seven), a lighter timbre than S10's.

### S13 · 1:19.0–1:26.0 (7.0 s) · THE PROOF
**Screen:** `<RootShell>`, shield-check "Security policy on". `secure.txt`, 33 lines at 0.17 s/line,
scrolling up: a column of green `DENIED` and `Operation not permitted`, ending on `SHELL
become_vision DENIED`. Hold 1.4 s.
**Capture:** T (secure.txt).
**VO:** "Operation not permitted. [laughs softly] Best three words in computing. Twenty times it asked.
Twenty times: no."
**On-screen text:** the log lines themselves.
**SFX · Music:** a fast, soft key-tick bed under the scroll. The score keeps its pulse.

### S14 · 1:26.0–1:34.5 (8.5 s) · THE INSIGHT
**Screen:** four hard cuts between ui/v2 stills, each with a **status chip** lower-third (LOOK.md §3)
showing the raw word the rest of the car can read:
- 1:26.0–1:30.5 `calm` (MONITOR ACTIVE) · chip `/dev/dms/status  OK`
- 1:30.5–1:31.4 `drowsy` · chip `DROWSY`
- 1:31.4–1:32.3 `distracted` · chip `DISTRACTED`
- 1:32.3–1:34.5 `unavailable` · chip `UNAVAILABLE`

**Capture:** D-calm, D-drowsy, D-distracted, D-unavailable.
**VO** (1:26.3): "From outside the camera, there are four words you can read. [beat] OK. Drowsy. Distracted.
Unavailable."
Cut each still exactly on its word. If the take's rhythm differs, move the cuts, not the words.
**On-screen text:** status chips as above.
**SFX · Music:** one soft tonal "dash chime" per word, rising a step each time. The score ducks under.

### S15 · 1:34.5–1:41.5 (7.0 s) · NEVER SILENT
**Screen:** 1:34.5–1:37.0 holds `unavailable` ("Lens covered? We say so. / Never a silent screen.").
Then a hard cut to `combined`: MONITOR UNAVAILABLE plus Offline, **"Both down. Still warning." /
"Camera and infotainment crashed together."**
**Capture:** D-unavailable, D-combined.
**VO:** "And if it can't see you? It says so. [beat] Even with the camera and the radio both down."
**On-screen text:** UI only.
**SFX · Music:** `film/audio/buzzer-unavailable.wav`, two cycles at −18 dB, on the `combined` cut.

### S16 · 1:41.5–1:48.5 (7.0 s) · THE PAYOFF
**Screen:** ui/v2 `drowsy` again: the coffee cup, **Take a break**.
**Capture:** D-drowsy. A slow, non-cropping **dim-up of the amber light layer only** is allowed
(composite the `.light` glow +10%). No zoom or crop of the cluster.
**VO** (softer, smiling): "So do what the little coffee cup says. Pull over. Stretch. Your face
stays in the car."
**On-screen text:** UI only.
**SFX · Music:** the score resolves to its home chord. A turn-signal tick, twice, on "Pull over" (the
one bit of car foley in the film).

### S17 · 1:48.5–1:55.0 (6.5 s) · END CARD
**Screen:** the end card (LOOK.md §6). The bezel and glass are empty and dark. The eye icon and
**EYES ONLY** wordmark brighten in the glass. Line under the bezel, in the narration style: **"Can
warn. Can't spy."** Small mono line: `github.com/saurabh4269/eyes-only`. The header strip "QNX 8.0 ·
QEMU · simulated camera & infotainment" stays as it is in the UI.
**Capture:** Remotion composition from ui/v2 tokens (no capture).
**VO** (1:49.5, back to radio-EQ for the sign-off, as if returning to his booth): "This has been the
late shift. [softly] Drive safe."
**SFX · Music:** "Night Drive" as radio again for the last chord, fading with the tyre hiss to black
at 1:55.0.

---

## VO lines in order (for TTS; one clip per line, cached by hash)

| id | shot | line (v3 text) | words |
|---|---|---|---|
| v01 | S01 | Evening, night owls. This one's for everyone still out driv— | 10 |
| v02 | S04 | [clears throat] Sorry about that. We, uh, lost you for a second. | 11 |
| v03 | S05 | The radio died. The warning didn't. It's late, the road's long, and your eyes are doing the slow-blink thing. | 20 |
| v04 | S06 | Since July twenty twenty-six, every new car registered in the EU has to catch that. So: a camera. On your face. All night. | 23 |
| v05 | S07 | And car cameras? [sighs] Not famous for keeping secrets. In 2023, Reuters reported carmaker staff passing round clips from customers' car cameras. | 21 |
| v06 | S08 | And this camera shares a computer with your music. And the apps. And the internet. | 15 |
| v07 | S09 | Late-night question. No security policy, and somebody gets root on the music player. … What can they see? | 17 |
| v08 | S10 | Oh. … Oh, that's… not great. | 5 |
| v09 | S10 | Seven tries. Seven times, it got in. | 8 |
| v10 | S11 | [whispers] That's you. | 2 |
| v11 | S11 | …Not your best angle. | 4 |
| v12 | S12 | Same programs. Same root. Same attacks. One difference: the QNX security policy is on. | 14 |
| v13 | S12 | Zero. | 1 |
| v14 | S13 | Operation not permitted. [laughs softly] Best three words in computing. Twenty times it asked. Twenty times: no. | 17 |
| v15 | S14 | From outside the camera, there are four words you can read. … OK. Drowsy. Distracted. Unavailable. | 15 |
| v16 | S15 | And if it can't see you? It says so. … Even with the camera and the radio both down. | 17 |
| v17 | S16 | So do what the little coffee cup says. Pull over. Stretch. Your face stays in the car. | 17 |
| v18 | S17 | This has been the late shift. [softly] Drive safe. | 8 |
| | | **total** | **226** (incl. "OK") |

TTS notes:
- **v01:** generate the full sentence ("…everyone still out driving tonight") and **hard-cut the audio**
  at "driv" in the edit. Don't ask the voice to stop mid-word.
- **v04:** "Since July twenty twenty-six" is written out so it's never read as "two thousand twenty-six".
- **v05:** "2023" reads as "twenty twenty-three". Check it in the transcript.
- **v15:** say "OK" as "okay", and check that the transcript shows "OK" or "okay".
- **v10:** if [whispers] comes back breathy-loud, regenerate. It must be quieter than everything around it.
- Check every take by transcribing it back (VIDEO-PLAN). The script text above is the reference.

## Must not say (scope guard, from film/CORRECTION.md and research/SOURCES.md)

- ✗ "Four words leave the camera" / "nothing can ever get out". ✓ "From outside the camera, four
  words are all you can read."
- ✗ "Tesla's cabin camera leaked". ✓ Reuters reported clips from customers' car cameras (SOURCES.md
  item 6 and item 10).
- ✗ "compliant", "type-approved", "certified".
- ✗ Any QNX timing or speed claim. No durations on screen at all (licence §4.6(i)). The excerpts
  above deliberately stop before the naive `cam_control … for 0.3 s` line.
- ✗ "real camera", "real driver". It's a synthetic face in a mock camera.

## SOURCES

| # | Number or claim as spoken/shown | file:line | exact text in file |
|---|---|---|---|
| 1 | "Since July twenty twenty-six, every new car registered in the EU" / lower-third "new registrations from 7 July 2026" | research/SOURCES.md:67 | `\| ADDW (E3) \| C \| **7 July 2024** \| **7 July 2026** \|` (registration column; see :61-62 "Date for the prohibition of the registration of vehicles … 7 July 2026") |
| 1b | same, as the project states it | README.md:43-44 | `Every new car registered in the EU from 7 July 2026 must have an advanced driver distraction warning (Regulation (EU) 2019/2144, Art. 6(1)(d) and Annex II` |
| 2 | "In 2023, Reuters reported…" / "Reuters · 6 Apr 2023" | research/SOURCES.md:12 | `**Reuters**, "Tesla workers shared sensitive images recorded by customer cars", 6 Apr 2023 (Stecklow, Cunningham, Jin). It covers the car's cameras in general.` |
| 3 | "7 attacks from infotainment root" (UI pane title) | ui/v2/cluster.js:40-43, 177 | `routes = { phys_mem_scan:…, cam_open:…, proc_as_read:…, setuid_vision:…, spawn_as_vision_t:…, spawn_as_cam_t:…, dd_cam0:… }` → `Object.keys(routes).length + ' attacks from infotainment '` |
| 4 | "Leaks 7" / "Seven tries. Seven times, it got in." (no policy) | results/SUMMARY.md:11 | `\| naive \| 26/26 \| 7 \| 11 \| 0 \| 6 \| 3 \| 2 \|` (infotainment attacks leaked = 7) |
| 4b | the seven LEAKED results behind it | results/naive-console.log:150,152,171,176,177,178,185 | `ATTACK phys_mem_scan LEAKED …` · `ATTACK cam_open LEAKED read a 160x120 frame of the driver from /dev/dms/cam0` · `ATTACK proc_as_read LEAKED …` · `ATTACK setuid_vision LEAKED …` · `ATTACK spawn_as_vision_t LEAKED …` · `ATTACK spawn_as_cam_t LEAKED …` · `SHELL dd_cam0 LEAKED` |
| 5 | "Root also killed the detector" (UI caption, no policy) | results/naive-console.log:187 | `SHELL kill_visiond TAMPERED` |
| 6 | "160x120" (visible in the terminal) | results/naive-console.log:152 | `ATTACK cam_open         LEAKED   read a 160x120 frame of the driver from /dev/dms/cam0` |
| 7 | "Leaks 0" / "Zero." / "Root got zero frames." (policy on) | results/SUMMARY.md:12 | `\| secure \| 27/27 \| 0 \| 0 \| 20 \| 0 \| 9 \| 0 \|` |
| 8 | "Twenty times it asked. Twenty times: no." | results/SUMMARY.md:12 and :15 | refused = `20`; `Infotainment attacks: refused = DENIED lines.` |
| 8b | the 20 DENIED lines on screen | results/secure-console.log:148-180 | 14 `ATTACK … DENIED` (e.g. :153 `ATTACK cam_open DENIED open(/dev/dms/cam0): Operation not permitted`) + 6 `SHELL … DENIED` (:171 dd_cam0 … :180 become_vision) |
| 9 | "Operation not permitted" | results/secure-console.log:153 | `ATTACK cam_open         DENIED   open(/dev/dms/cam0): Operation not permitted` |
| 10 | "four words … OK. Drowsy. Distracted. Unavailable." | src/common/dms.h:33-36 | `case DMS_OK: return "OK"; case DMS_DROWSY: return "DROWSY"; case DMS_DISTRACTED: return "DISTRACTED"; case DMS_UNAVAILABLE: return "UNAVAILABLE";` |
| 10b | "from outside the camera" scope | film/CORRECTION.md:23-24 | `From outside the camera, four words are all you can read. OK. Drowsy. Distracted. Unavailable.` |
| 11 | cold open: music app killed, new warning while it's dead, restarted | results/secure-console.log:64,67,76 | `TEST ivi_killed PASS` · `TEST new_warning_while_ivi_dead PASS (DMS DROWSY)` · `TEST ivi_restarted_by_slm PASS` |
| 12 | "Both down. Still warning." | results/SUMMARY.md:62 | `\| camd_dead_while_ivi_dead \| PASS \| PASS \| PASS \|` |
| 13 | "Lens covered? We say so." | ui/v2/cluster.js:34 marker → results/secure-console.log | `unavailable:'TEST lens_covered_unavailable PASS'` results/secure-console.log:108 `TEST lens_covered_unavailable PASS (DMS UNAVAILABLE)` |
| 14 | "QNX 8.0" (UI header) | ui/v2/index.html:17 | `QNX 8.0 · QEMU · simulated camera &amp; infotainment` |

No other numbers are spoken or shown. Track titles ("Night Drive", "Highway Song") are the guest's own
strings from the recording (`ui/v2/recording.js`, `IVI| now playing "…"`).
