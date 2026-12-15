# Correction for `closed-loop-qemu.mp4` (text only; nothing re-rendered)

The film was made before the round-2 tests. Round 2 found two covert channels that are open
in every image: named semaphores, and the value carried by a SIGCONT signal (ARCHITECTURE.md
§4, residuals 6 and 7). Each needs a **compromised detector working with compromised
infotainment code**. The film's "four words" lines are true for everything outside the camera
domain, infotainment root included, but they don't say that the detector itself is assumed
honest.

Each change below quotes the current text and gives the exact replacement. Source files:
`film/narration.txt` (voice) and `film/make-film.py` (`segments()`, cards). The film has not
been re-rendered with them yet.

## 1. Narration line n6 (voice, over the secure terminal replay)

Current:
> The law already says this footage must stay inside a closed loop. So we made the loop real.
> With the QNX security policy, the same attacks are refused. Four words leave the camera. O.K.
> Drowsy. Distracted. Unavailable.

Replacement:
> The law already says this footage must stay inside a closed loop. So we made the loop real.
> With the QNX security policy, the same attacks are refused. From outside the camera, four
> words are all you can read. OK. Drowsy. Distracted. Unavailable.

## 2. Closing title card, subtitle (`segments()`, second `mode='title'` card)

Current:
> It warns you. Four words are all that leave the camera.

Replacement:
> It warns you. From outside the camera, four words are all you can read.

## 3. Results card ("What the recorded runs show"): add one line after the exfil line

> Round 2: two covert channels stay open if the detector itself is compromised (named
> semaphores, signal values). See ARCHITECTURE.md §4.

## 4. "How this was made" card: add one line

> {d}Made before the round-2 tests; see film/CORRECTION.md for what they found.{/}

## If the film is shown without re-rendering

Put this text in the upload description, next to the existing disclosures:

> Since this film was made, further tests found two covert channels between a compromised
> detector and compromised infotainment code (named semaphores, SIGCONT signal values). They
> are documented in ARCHITECTURE.md §4. Everything the film shows is unchanged: infotainment on its
> own cannot read a frame. A compromised detector working with compromised infotainment could
> send frame bytes through those channels.
