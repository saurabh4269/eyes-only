# Story brief: Eyes Only (film v2)

**Project in one line** (checked against README.md, WRITEUP.md, `results/SUMMARY.md`, `ui/v2/cluster.js`):
a driver-monitoring camera on QNX 8.0 whose frames stay inside two jailed processes. From outside
the camera, infotainment running as root included, the only thing anyone can read is one of four
words (`OK`, `DROWSY`, `DISTRACTED`, `UNAVAILABLE`). The warning still reaches the driver when
infotainment is dead, and losing the camera is announced, never silent.

Background only: `film/closed-loop-qemu.mp4`, `film/narration.txt`, `docs/VIDEO.md` (the user found
the old film too dry). **`film/CORRECTION.md` is binding:** never say "four words leave the camera".
Say "from outside the camera, four words are all you can read".

## The six answers

1. **Whose moment?** You, the driver, late on a long road with the radio on. Your eyes are starting to
   slow-blink, and you're glad something is watching out for you. Underneath, you're a little uneasy
   about who else gets to watch. Second person, spoken to by the late-night radio host who's keeping
   you company.
2. **Why do today's options fail them?** The camera that keeps you awake points at your face for the
   whole drive (EU: every new car registered since 7 July 2026 needs a distraction warning). It runs
   on the same computer as the music, the apps and the updates, which is the most exposed code in the
   car. Car-camera clips have escaped before (Reuters, 6 Apr 2023). So the warning depends on the
   radio not crashing, and your face depends on the radio not being hacked.
3. **The one reframing insight:** *Your car's camera should be able to warn you, never tell on you.
   From outside the camera, four words are all anyone can read.* The short version, shown in the UI:
   **"Music died. Warning didn't."**
4. **What makes it real?** The real cluster UI (`ui/v2`) replaying the recorded QEMU runs, event by
   event. The real ASCII face that infotainment root pulled out of the camera in the run without a
   policy (`results/naive-console.log:152-169`), against the same attack's wall of `Operation not
   permitted` with the policy on (`results/secure-console.log:149-168`). Counts from
   `results/SUMMARY.md`: no policy, 7 leaked; policy on, 0 leaked and 20 refused. warnd's own buzzer
   pattern (`film/audio/buzzer-drowsy.wav`). The EU date and the Reuters report from
   `research/SOURCES.md`.
5. **The one strong example, start to finish:** one night's drive on one dashboard. The radio dies
   mid-sentence, the screen goes dark, and the drowsiness warning still lights up amber. slm brings
   the radio back. Then the twist: the same car with no security policy, where root on the music
   player gets your face. Then the same attacks with the policy on, where root gets zero frames and
   the dashboard can say only four words. The camera covered, or the camera and the radio crashed
   together, and it still says so. It ends on the coffee cup: **Take a break**.
6. **How does the person end?** You pull over for that coffee. The car warned you and kept your face
   to itself. Closing line from the host: *"Do what the little coffee cup says. Pull over. Your face
   stays in the car. This has been the late shift. Drive safe."*

## The twist and where it lands

- **Twist:** the camera that just saved you shares a computer with the music player. Without the
  security policy, root on that music player draws **your face** in its terminal, line by line
  (*"That's you. Not your best angle."*). Then comes the flip: same programs, same root, same attacks,
  policy on, zero frames.
- **Placement:** the question is set up at 0:44.5. The tiles flip red from 0:52 and the ASCII face draws
  at 1:00.5–1:08. That's the middle third of a 115 s film (38–77 s). Nothing before 0:44 hints that the
  camera can be read: the title, the cold open and the first minute are all about the warning
  surviving.

## Choices (one reason each)

- **Hook shape:** a lived moment, run as a real product demo. The cold open is the UI's own best
  moment (`?play=kill`): the radio host is cut off mid-word, and the warning still lights up. It's
  fun, it's real, and it states half the product in 10 seconds without a word of explanation.
- **Register and music:** a calm night drive with dry wit and a cold prickle at the twist. The bed is
  slow, warm synth with a soft late-FM pulse, around 72 BPM. It drops to tyre hiss and silence for
  the kill and for the face. Original music only (ElevenLabs music API).
- **Voice:** a low male late-night radio host in his 40s. Soft North American, close-mic, unhurried,
  intimate, amused. The person is alone in a car at night, and the radio is the companion who's
  "there" with them. The device pays off twice: his voice dies with the radio in the cold open, and
  he comes back when slm restarts it. The set's other voices are a bubbly game-show host, a gravelly
  arcade announcer, a deadpan British inspector and a soft dad, so nothing else in the set is a
  hushed FM host.
- **Narration share:** about 55%. The product carries 0:04–0:12 (kill → silence → amber + warnd's
  buzzer), the tile flips and the face. The UI's own headline under the cluster is the caption, so
  no extra subtitles are burned in (CAPTURE.md says to omit any extra caption overlay).
- **Tech in the story?** Only one piece, the QNX security policy, because it *is* the twist's flip
  ("one difference: the QNX security policy is on"). slm appears only as "the radio came back".
  Typed channels, the shm guard, jails and so on belong in the write-up.
- **Nearest reference:** the Aevy short. From it: start inside the moment, in a tense, intimate
  voice; one insight that changes how you see it; end on the person's choice (pull over). From Maga:
  the "someone else's view" (root's terminal) arrives late, not split-screen throughout.
- **Real-world footage needed:** none. Everything is the real ui/v2 replaying recorded runs plus the
  real console excerpts. No staged car interior, no real face (the project has never run a real face,
  and the film doesn't pretend it has).
- **Length target:** 115 s (1:55). The full story (moment, twist, flip, insight, proof, payoff) needs about
  that, and anything shorter drops either the "never silent" proof or the payoff.

## Beats → shots

| # | Beat | Line (VO / UI caption) | Picture (real frame / recording) | Sound |
|---|------|------------------------|----------------------------------|-------|
| 1 | Cold open: moment | VO "Evening, night owls. This one's for everyone still out driv—" / UI "Music on. Monitor on." | `?play=kill`, first frame held, then playing | "Night Drive" radio bed, host on air |
| 2 | Cold open: failure that isn't | — / UI "Music died. The monitor keeps watching." | `?play=kill` shutter → Offline | tape-stop, music and voice cut dead, tyre hiss |
| 3 | Cold open: the warning | — / UI "Music died. Warning didn't." | `?play=kill` DROWSY lights amber | warnd buzzer-drowsy pattern |
| 4 | Radio back | VO "[clears throat] Sorry about that. We, uh, lost you for a second." / UI "Music's back." | `?play=kill` restart, OK | bed fades back in mid-phrase |
| 5 | The moment, named | VO about your eyes doing the slow-blink thing | `?scene=drowsy` | bed low |
| 6 | Why it matters (law) | VO since July 2026, a camera on your face all night | `?scene=calm` "Watching. Not recording." | bed |
| 7 | Why today fails | VO Reuters, 2023, car-camera clips passed around | `?scene=distracted` | bed thins |
| 8 | Setup | VO the camera shares a computer with the music | `?scene=before` "Two separate programs." | bed |
| 9 | The question | VO "No security policy. Somebody gets root on the music player. What can they see?" | `?play=naive` pre-roll, "Security policy off" in red | bed drops to a single low note |
| 10 | **Twist** | VO "Oh… that's not great." "Seven tries. Seven times, it got in." / UI "Root saw the driver." | `?play=naive` tiles flip LEAKED, counter climbs to 7 | tick per tile, sub-drop at 7 |
| 11 | **The face** | VO [whispers] "That's you." … "Not your best angle." | terminal: naive excerpt, face draws row by row | silence, soft CRT hum |
| 12 | The flip | VO "Same programs. Same root. Same attacks. One difference: the QNX security policy is on." / UI "Root got zero frames." | `?play=secure` tiles flip BLOCKED, counter 0 | bed returns warm |
| 13 | Proof | VO "Operation not permitted. Best three words in computing. Twenty times it asked. Twenty times, no." | terminal: secure excerpt, wall of DENIED | soft key ticks |
| 14 | Insight | VO "From outside the camera, there are four words you can read. OK. Drowsy. Distracted. Unavailable." | four stills: calm / drowsy / distracted / unavailable + status chip | a soft tone on each word |
| 15 | Never silent | VO "And if it can't see you, it says so. Even with the camera and the radio both down." / UI "Both down. Still warning." | `?scene=combined` | buzzer-unavailable pattern, low |
| 16 | Payoff | VO "So do what the little coffee cup says. Pull over. Stretch. Your face stays in the car." | `?scene=drowsy` (the coffee cup, "Take a break") | bed resolves |
| 17 | Close | VO "This has been the late shift. Drive safe." | end card in ui/v2 style: EYES ONLY, "Can warn. Can't spy." | bed's last chord, tyre hiss fades |

The full timings, capture commands and sources are in `SCRIPT.md`.

## Disclosures (in the upload text and AUDIT, never in the film)

- **AI voice and music:** the narration is an ElevenLabs v3 voice. The music and SFX are generated
  (ElevenLabs). The buzzer is re-created from warnd's on/off rule (`film/make-assets.py:160`).
- **The "radio" is dramatised:** the infotainment stand-in (`src/ivi/ivi.c`) plays no audio. The music
  bed, and the host's voice cutting out and returning, are sound design synced to the real `slm: …
  'ivi' … terminated by uncaught signal 9` and restart events in the recording.
- **Scripted input, pacing:** the harness kills infotainment on purpose (`kill -9`) and scripts the
  synthetic face's eyes. The cluster replays at the UI's editorial pace (holds in `cluster.js:220-241`),
  not at guest speed. Terminal lines appear at viewing pace. One own-software timing figure is trimmed
  from the naive excerpt.
- **Simulated:** QNX 8.0 in QEMU x86_64, a mock camera that draws a synthetic face, a stand-in
  infotainment program, and a cluster drawn on the host from warnd's serial lines.
- **Scope of the claim:** two covert channels stay open between a *compromised detector* and
  *compromised infotainment* (named semaphores, SIGCONT value; ARCHITECTURE.md §4). The film's claims
  are scoped to "from outside the camera", per CORRECTION.md.

Full list: `AUDIT-PLAN.md`.

## Stranger test (fill in after the cut)

- Problem felt within ~10 s?
- One repeatable line? (target: "Music died. Warning didn't." / "Can warn. Can't spy.")
- One example seen through to the payoff?
- Twist still a surprise at 0:52?
- Not yet listened to by a human:
