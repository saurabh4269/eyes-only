# Eyes Only film v2: audit plan

What's real, what's simulated, what's dramatised, and where every number comes from. This becomes
`AUDIT.md` after the cut (VIDEO-PLAN deliverables), and its disclosures go in UPLOAD.md. **None of
this goes inside the film.**

## Real (recorded output, replayed)

- **The cluster UI** (`ui/v2/`) replays recorded guest events: warnd's `CLUSTER SHOW` lines, slm's
  termination lines, `IVI| now playing` and the harness markers (`ui/v2/recording.js`, extracted by
  `ui/v2/capture.py` from `results/{secure,naive}-events.jsonl`). The order of events is the run's.
- **Bundled recording vs committed results:** `recording.js` was extracted at `a7442e9`. `results/`
  was re-run since (last at `1175d8a`), with the same counts in `results/SUMMARY.md` (naive 7 leaked;
  secure 0 leaked, 20 refused). Before capture, either run `python3 ui/v2/capture.py --refresh` (and
  say so here) or state "UI replays the a7442e9 run; counts identical to the current SUMMARY.md".
- **Terminal shots** (S11, S13) are verbatim lines from `results/naive-console.log:147-169` and
  `results/secure-console.log:148-180`, cut with `sed` and not edited. This differs from the old
  film's excerpt, which used an older run (`film/source-run/`), synthesised a command line and trimmed
  a timing figure. v2 needs neither, because the excerpts begin at the harness's own line and stop
  before the `cam_control … for 0.3 s` line.
- **The ASCII face** is the attack tool's rendering of a 160×120 frame it read from `/dev/dms/cam0`
  in the run without a policy. The face is the mock camera's **synthetic** face, not a person.
- **Buzzer sounds** (`film/audio/buzzer-*.wav`) are re-created from warnd's own on/off rule
  (`film/make-assets.py:160-186`, sampling `gpio_tick()` in `src/warn/out_gpio.c`). The 2.7 kHz tone
  stands in for a real buzzer part.

## Simulated (say so in the upload text)

- QNX 8.0 runs in **QEMU x86_64**, not on hardware. The Pi 5 build compiles but hasn't run on a board.
- **Mock camera** with a synthetic face (eyes open/closed/away and faults injected by the harness).
  No real face has been tried.
- **Infotainment is a stand-in program** (`src/ivi/ivi.c`) that reports a track title. It is not a
  real head unit and plays no audio.
- **The cluster is drawn on the host** from the lines warnd writes to the guest's cluster serial
  port. On the Pi, warnd draws it with QNX Screen.

## Dramatised or edited (say so in the upload text)

- **The "radio":** the music and the host's voice coming from the car radio are sound design. They're
  cut at the real `slm: Component 'ivi' … terminated by uncaught signal 9` event and return at the real
  restart (`TEST ivi_restarted_by_slm PASS`). The stand-in plays no sound.
- **"The radio died"** is the harness's deliberate `kill -9` of infotainment (a crash test), not a
  spontaneous crash.
- **Pacing:** the cluster's `?play=` holds are editorial (`cluster.js:220-241`, "These holds are
  editorial pacing for the film. The event order is unchanged."). The cold open's first frame is held
  2.8 s longer, S09's first frame 4.7 s longer, and 1.4 s with no visible change is dropped from
  S12. Terminal lines are revealed at viewing pace, not guest pace. Stills are held as long as the
  VO needs.
- **The run order is rearranged for story.** In the recording, the policy-on run comes first and the
  no-policy run is a separate boot of the same binaries. The film shows the no-policy run first (the
  twist), then the policy-on run. Both are separate real runs, so nothing is spliced inside a run.
- **Status chips (S14)** are film overlays naming the word the status line carries for each cluster
  state (`OK` ↔ MONITOR ACTIVE, from `cluster.js:19-25` and `src/common/dms.h:33-36`).
- **AI voice:** ElevenLabs `eleven_v3` (character "the Late Shift host"). **AI music and SFX:**
  ElevenLabs music/SFX APIs (the "Night Drive" cue, tape-stop, ticks, chimes, turn-signal).
  Each VO take is checked by transcribing it back against SCRIPT.md.
- The music app's track titles ("Night Drive", "Highway Song") are the guest's own strings. The film
  score is named after the first one, but it is not that track (there is no such audio).

## Claim scope (must stay true; from CORRECTION.md, ARCHITECTURE.md §4 and research/SOURCES.md)

- The film says **"From outside the camera, there are four words you can read"**. Infotainment, root
  included, gets zero frames (`results/SUMMARY.md:12`). It does **not** say "four words leave the
  camera".
- **Not in the film, disclosed in the upload text:** two covert channels stay open in every image
  between a *compromised detector* and *cooperating compromised infotainment* (named semaphores, the
  SIGCONT signal value; ARCHITECTURE.md §4, `results/SUMMARY.md` round-2 table: `v_sigqueue_ivi
  LEAKED`, `i_sem_open SHARED`). Bandwidth was not measured.
- In the secure (infotainment-root) image, root may signal slm (`i_signal_slm TAMPERED`). The prod
  image (infotainment uid 200) refuses it. The film shows the secure image, where infotainment is
  root, so the attacker is as strong as possible.
- Reuters 2023 reported carmaker (Tesla) staff sharing images from customer cars' cameras **in
  general**, and the film says "car cameras". Never "cabin camera" (SOURCES.md items 6 and 10).
- EU date: new **registrations** from 7 July 2026 (SOURCES.md:61-67). The film doesn't claim the
  project is compliant, certified or type-approved.
- **Licence §4.6(i):** no QNX timing or performance numbers anywhere, and no QNX-vs-Linux comparison.
  The naive/secure comparison is the same binaries with and without our policy: counts only.

## Number sources

The full table is at the end of SCRIPT.md (`## SOURCES`, rows 1–14). Every number spoken or shown:
7 July 2026; 2023 (and 6 Apr 2023); 7 attacks/tiles; 7 leaked; 160x120 (visible in the log); 0
leaked; 20 refused (20 DENIED lines visible); four words; QNX 8.0 (UI header). Track titles and log
pids/addresses appear only because they're in the verbatim log lines.

## Before upload

- [ ] Transcribe the final mix. Every VO line matches SCRIPT.md (watch "OK", "2023", "twenty
      twenty-six").
- [ ] Contact sheet: one frame every 5 s. No zoom crops the cluster, and the header strip is always
      visible on cluster shots.
- [ ] `grep -cE '^(ATTACK|SHELL) +\S+ +DENIED' film/v2/terminal/secure.txt` is 20.
- [ ] No duration figure appears in any frame.
- [ ] `github.com/saurabh4269/eyes-only` is public (it's private as of 2026-12-15).
- [ ] Previous cut kept as `<name>_v<N>-<label>.mp4` before any rebuild.
- [ ] Stranger test (BRIEF.md) filled in, and "not yet listened to by a human" stated plainly.

## Upload-text disclosure (draft)

> Recorded QNX 8.0 runs in QEMU x86_64 with a simulated camera (a synthetic face) and a stand-in
> infotainment program; the cluster is drawn on the host from warnd's output. The car-radio music and
> the host's voice cutting out are sound design synced to the real infotainment kill and restart
> events; the stand-in plays no audio. Replays are paced for viewing. Narration is an AI voice;
> music and sound effects are AI-generated; the buzzer is re-created from warnd's own pattern. Two
> covert channels remain between a compromised detector and compromised infotainment (named
> semaphores, SIGCONT values; ARCHITECTURE.md §4). Infotainment on its own, even as root, got no frame.
